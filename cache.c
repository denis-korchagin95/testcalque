#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "headers/cache.h"
#include "headers/compiler.h"
#include "headers/string.h"
#include "headers/allocator.h"
#include "headers/source.h"
#include "headers/util.h"


#define CACHE_INITIAL_CAPACITY (1024)

/*
 * The time of the last change has a limited precision, so a file which was changed right before it was read
 * may change again and keep the same time. Such files are compared by the content the next time.
 */
#define MIN_UNCHANGED_SECONDS (2)
#define CHANGED_RECENTLY (-1)

#define HASH_INITIAL_VALUE (((uint64_t) 0xcbf29ce4u << 32) | 0x84222325u)
#define HASH_PRIME (((uint64_t) 0x100u << 32) | 0x1b3u)


static struct memory_blob_pool cache_pool;
static pid_t cache_owner_pid;


/* FNV-1a */
static uint64_t hash_bytes(uint64_t hash, const void * bytes, size_t len)
{
    const unsigned char * current = bytes;
    size_t i;

    for (i = 0; i < len; ++i) {
        hash ^= current[i];
        hash *= HASH_PRIME;
    }
    return hash;
}

static uint64_t hash_file_content(const char * path)
{
    char buffer[4096];
    uint64_t hash = HASH_INITIAL_VALUE;
    size_t len;
    FILE * f = fopen(path, "rb");

    if (f == NULL) {
        return 0;
    }
    while ((len = fread(buffer, 1, sizeof(buffer), f)) > 0) {
        hash = hash_bytes(hash, buffer, len);
    }
    fclose(f);
    return hash;
}


void cache_init(void)
{
    memory_blob_pool_init(&cache_pool, DEFAULT_MEMORY_BLOB_SIZE, DEFAULT_MEMORY_BLOB_ALIGNMENT);
}

void cache_destroy(void)
{
    memory_blob_pool_free(&cache_pool, false);
}

void cache_set_owner_pid(void)
{
    cache_owner_pid = getpid();
}

int cache_is_owner(void)
{
    return getpid() == cache_owner_pid;
}

static void * cache_alloc(size_t size)
{
    return memory_blob_pool_alloc(&cache_pool, size);
}


struct writer {
    FILE * file;
    uint64_t hash;
};

static int write_bytes(struct writer * writer, const void * bytes, size_t len)
{
    writer->hash = hash_bytes(writer->hash, bytes, len);
    return fwrite(bytes, 1, len, writer->file) == len;
}

static int write_uint32(struct writer * writer, uint32_t v)
{
    return write_bytes(writer, &v, sizeof(v));
}

static int write_int64(struct writer * writer, int64_t v)
{
    return write_bytes(writer, &v, sizeof(v));
}

static int write_uint64(struct writer * writer, uint64_t v)
{
    return write_bytes(writer, &v, sizeof(v));
}


struct read_buffer {
    const unsigned char * data;
    uint32_t len;
    uint32_t pos;
};

static const unsigned char * buf_skip(struct read_buffer * buf, uint32_t size)
{
    const unsigned char * start = buf->data + buf->pos;

    if (size > buf->len - buf->pos) return NULL;
    buf->pos += size;
    return start;
}

static int buf_read(struct read_buffer * buf, void * dest, uint32_t size)
{
    const unsigned char * start = buf_skip(buf, size);

    if (start == NULL) return 0;
    memcpy(dest, start, size);
    return 1;
}

static int buf_read_uint32(struct read_buffer * buf, uint32_t * v)
{
    return buf_read(buf, v, sizeof(*v));
}

static int buf_read_int64(struct read_buffer * buf, int64_t * v)
{
    return buf_read(buf, v, sizeof(*v));
}

static int buf_read_uint64(struct read_buffer * buf, uint64_t * v)
{
    return buf_read(buf, v, sizeof(*v));
}

static struct string * buf_read_string_field(struct read_buffer * buf)
{
    uint32_t len;
    const unsigned char * value;

    if (!buf_read_uint32(buf, &len)) return NULL;
    if (len == 0xFFFFFFFF) return NULL;
    value = buf_skip(buf, len);
    return value == NULL ? NULL : make_string((const char *) value, len);
}


static int write_string_field(struct writer * writer, struct string * s)
{
    if (s == NULL) {
        return write_uint32(writer, 0xFFFFFFFF);
    }
    if (!write_uint32(writer, s->len)) return 0;
    if (s->len > 0) {
        if (!write_bytes(writer, s->value, s->len)) return 0;
    }
    return 1;
}

static int serialize_test_suite(struct writer * writer, struct test_suite * suite)
{
    uint32_t name_len;
    unsigned int i;

    name_len = (uint32_t)strlen(suite->name);
    if (!write_uint32(writer, name_len)) return 0;
    if (!write_bytes(writer, suite->name, name_len)) return 0;

    if (!write_uint32(writer, suite->tests_count)) return 0;

    for (i = 0; i < suite->tests_count; ++i) {
        struct abstract_test * test = suite->tests[i];

        if (!write_uint32(writer, test->kind)) return 0;
        if (!write_uint32(writer, test->flags)) return 0;
        if (!write_uint32(writer, test->timeout)) return 0;
        if (!write_string_field(writer, test->name)) return 0;

        if (test->kind == TEST_KIND_PROGRAM_RUNNER) {
            struct program_runner_test * prt = (struct program_runner_test *)test;
            if (!write_uint32(writer, prt->given_type)) return 0;
            if (!write_string_field(writer, prt->given_filename)) return 0;
            if (!write_string_field(writer, prt->given_file_content)) return 0;
            if (!write_string_field(writer, prt->given_path)) return 0;
            if (!write_string_field(writer, prt->program_path)) return 0;
            if (!write_string_field(writer, prt->program_args)) return 0;
            if (!write_string_field(writer, prt->expected_stdout)) return 0;
            if (!write_string_field(writer, prt->expected_stderr)) return 0;
            if (!write_uint32(writer, prt->expected_exit_code)) return 0;
        }
    }
    return 1;
}


static struct test_suite * deserialize_test_suite(
    struct read_buffer * buf,
    struct source * source
) {
    uint32_t name_len, tests_count, i;
    const unsigned char * name_bytes;
    const char * name;
    struct test_suite * suite;

    if (!buf_read_uint32(buf, &name_len)) return NULL;
    name_bytes = buf_skip(buf, name_len);
    if (name_bytes == NULL) return NULL;
    name = make_string((const char *) name_bytes, name_len)->value;

    if (!buf_read_uint32(buf, &tests_count)) return NULL;

    suite = memory_blob_pool_alloc_zeroed(&memory_pool, sizeof(struct test_suite));
    suite->source = source;
    suite->name = name;
    suite->tests_count = tests_count;
    suite->tests = (struct abstract_test **)memory_blob_pool_alloc(
        &memory_pool, tests_count * sizeof(void *)
    );

    for (i = 0; i < tests_count; ++i) {
        uint32_t kind, flags, timeout;

        if (!buf_read_uint32(buf, &kind)) return NULL;
        if (!buf_read_uint32(buf, &flags)) return NULL;
        if (!buf_read_uint32(buf, &timeout)) return NULL;

        if (kind == TEST_KIND_PROGRAM_RUNNER) {
            struct program_runner_test * prt = memory_blob_pool_alloc_zeroed(
                &memory_pool, sizeof(struct program_runner_test)
            );
            prt->base.kind = kind;
            prt->base.flags = flags;
            prt->base.timeout = timeout;
            prt->base.test_suite = suite;
            prt->base.name = buf_read_string_field(buf);
            string_protect(prt->base.name);

            if (!buf_read_uint32(buf, &prt->given_type)) return NULL;
            prt->given_filename = buf_read_string_field(buf);
            prt->given_file_content = buf_read_string_field(buf);
            prt->given_path = buf_read_string_field(buf);
            prt->program_path = buf_read_string_field(buf);
            prt->program_args = buf_read_string_field(buf);
            prt->expected_stdout = buf_read_string_field(buf);
            prt->expected_stderr = buf_read_string_field(buf);
            if (!buf_read_uint32(buf, &prt->expected_exit_code)) return NULL;

            string_protect(prt->given_filename);
            string_protect(prt->given_file_content);
            string_protect(prt->given_path);
            string_protect(prt->program_path);
            string_protect(prt->program_args);
            string_protect(prt->expected_stdout);
            string_protect(prt->expected_stderr);

            suite->tests[i] = (struct abstract_test *)prt;
        } else {
            return NULL;
        }
    }
    return suite;
}


static unsigned int find_slot(struct cache_store * store, const char * path)
{
    unsigned int mask = store->slot_count - 1;
    unsigned int slot = (unsigned int) hash_bytes(HASH_INITIAL_VALUE, path, strlen(path)) & mask;

    while (store->slots[slot] != 0 && strcmp(store->entries[store->slots[slot] - 1].path, path) != 0) {
        slot = (slot + 1) & mask;
    }
    return slot;
}

static void set_capacity(struct cache_store * store, unsigned int capacity)
{
    struct cache_entry * entries = cache_alloc(capacity * sizeof(struct cache_entry));
    unsigned int i;

    if (store->entry_count > 0) {
        memcpy(entries, store->entries, store->entry_count * sizeof(struct cache_entry));
    }
    store->entries = entries;
    store->entry_capacity = capacity;

    /* it must be a power of two and bigger than the capacity, see find_slot */
    store->slot_count = capacity * 2;
    store->slots = memory_blob_pool_alloc_zeroed(&cache_pool, store->slot_count * sizeof(unsigned int));
    for (i = 0; i < store->entry_count; ++i) {
        store->slots[find_slot(store, entries[i].path)] = i + 1;
    }
}

static struct cache_entry * find_entry(struct cache_store * store, const char * path)
{
    unsigned int index = store->slots[find_slot(store, path)];

    return index == 0 ? NULL : &store->entries[index - 1];
}

static struct cache_entry * add_entry(struct cache_store * store, const char * path)
{
    struct cache_entry * entry;

    if (store->entry_count >= store->entry_capacity) {
        set_capacity(store, store->entry_capacity * 2);
    }
    entry = &store->entries[store->entry_count++];
    memset(entry, 0, sizeof(struct cache_entry));
    entry->path = path;
    store->slots[find_slot(store, path)] = store->entry_count;
    return entry;
}


static bool read_cache_file(const char * path, struct read_buffer * buf)
{
    FILE * f = fopen(path, "rb");
    unsigned char * data;
    long size;
    bool is_read;

    if (f == NULL) return false;

    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) <= 0 || (unsigned long) size > UINT32_MAX) {
        fclose(f);
        return false;
    }
    rewind(f);

    data = cache_alloc((size_t) size);
    is_read = fread(data, 1, (size_t) size, f) == (size_t) size;
    fclose(f);

    buf->data = data;
    buf->len = (uint32_t) size;
    buf->pos = 0;
    return is_read;
}

static bool read_entry(struct cache_store * store, struct read_buffer * buf)
{
    struct cache_entry values;
    struct cache_entry * entry;
    uint32_t path_size;

    memset(&values, 0, sizeof(struct cache_entry));

    if (!buf_read_uint32(buf, &path_size) || path_size == 0) return false;
    values.path = (const char *) buf_skip(buf, path_size);
    if (values.path == NULL || values.path[path_size - 1] != '\0') return false;

    if (!buf_read_int64(buf, &values.changed_at)) return false;
    if (!buf_read_int64(buf, &values.modified_at)) return false;
    if (!buf_read_int64(buf, &values.file_size)) return false;
    if (!buf_read_uint64(buf, &values.inode)) return false;
    if (!buf_read_uint64(buf, &values.content_hash)) return false;
    if (!buf_read_uint64(buf, &values.data_hash)) return false;
    if (!buf_read_uint32(buf, &values.data_len)) return false;
    values.data = buf_skip(buf, values.data_len);
    if (values.data == NULL) return false;

    entry = find_entry(store, values.path);
    if (entry == NULL) {
        entry = add_entry(store, values.path);
    }
    *entry = values;
    return true;
}

static void write_entry(struct writer * writer, struct cache_entry * entry)
{
    uint32_t path_size = (uint32_t) strlen(entry->path) + 1;
    long header_pos, data_pos, data_end;

    write_uint32(writer, path_size);
    write_bytes(writer, entry->path, path_size);
    write_int64(writer, entry->changed_at);
    write_int64(writer, entry->modified_at);
    write_int64(writer, entry->file_size);
    write_uint64(writer, entry->inode);
    write_uint64(writer, entry->content_hash);

    if (entry->data != NULL) {
        write_uint64(writer, entry->data_hash);
        write_uint32(writer, entry->data_len);
        write_bytes(writer, entry->data, entry->data_len);
        return;
    }

    header_pos = ftell(writer->file);
    write_uint64(writer, 0);
    write_uint32(writer, 0);
    data_pos = ftell(writer->file);

    writer->hash = HASH_INITIAL_VALUE;
    serialize_test_suite(writer, entry->suite);
    data_end = ftell(writer->file);

    fseek(writer->file, header_pos, SEEK_SET);
    write_uint64(writer, writer->hash);
    write_uint32(writer, (uint32_t) (data_end - data_pos));
    fseek(writer->file, data_end, SEEK_SET);
}

static bool should_be_saved(struct cache_entry * entry)
{
    struct stat st;

    if (entry->data == NULL && entry->suite == NULL) return false;

    return entry->is_used || stat(entry->path, &st) == 0;
}


struct cache_store * cache_load(const char * path)
{
    struct cache_store * store = memory_blob_pool_alloc_zeroed(&cache_pool, sizeof(struct cache_store));
    struct read_buffer buf;
    const unsigned char * magic;
    uint32_t version, entry_count, i;

    set_capacity(store, CACHE_INITIAL_CAPACITY);

    if (!read_cache_file(path, &buf)) {
        return store;
    }

    magic = buf_skip(&buf, CACHE_MAGIC_SIZE);
    if (magic == NULL || memcmp(magic, CACHE_MAGIC, CACHE_MAGIC_SIZE) != 0
        || !buf_read_uint32(&buf, &version) || version != CACHE_VERSION
        || !buf_read_uint32(&buf, &entry_count)) {
        return store;
    }

    for (i = 0; i < entry_count; ++i) {
        if (!read_entry(store, &buf)) {
            store->is_changed = true;
            break;
        }
    }
    return store;
}


struct test_suite * cache_lookup(struct cache_store * store, struct source * source)
{
    /* the time must be taken before the file is read */
    time_t now = time(NULL);
    struct stat st;
    struct cache_entry * entry;
    struct test_suite * suite = NULL;

    if (stat(source->filename, &st) != 0) return NULL;

    entry = find_entry(store, source->filename);
    if (entry == NULL) {
        entry = add_entry(store, source->filename);
    }
    entry->is_used = true;

    if (entry->changed_at != st.st_ctime
        || entry->modified_at != st.st_mtime
        || entry->file_size != st.st_size
        || entry->inode != st.st_ino
    ) {
        uint64_t content_hash = hash_file_content(source->filename);
        int64_t changed_at = now - st.st_ctime > MIN_UNCHANGED_SECONDS ? st.st_ctime : CHANGED_RECENTLY;

        if (entry->content_hash != content_hash || entry->file_size != st.st_size) {
            entry->data = NULL;
        }
        if (entry->data == NULL
            || entry->changed_at != changed_at
            || entry->modified_at != st.st_mtime
            || entry->inode != st.st_ino
        ) {
            store->is_changed = true;
        }
        entry->changed_at = changed_at;
        entry->modified_at = st.st_mtime;
        entry->file_size = st.st_size;
        entry->inode = st.st_ino;
        entry->content_hash = content_hash;
    }

    /* a damaged file must not change the results of tests */
    if (entry->data != NULL && hash_bytes(HASH_INITIAL_VALUE, entry->data, entry->data_len) == entry->data_hash) {
        struct read_buffer buf;
        buf.data = entry->data;
        buf.len = entry->data_len;
        buf.pos = 0;
        suite = deserialize_test_suite(&buf, source);
    }
    if (suite == NULL) {
        entry->data = NULL;
        store->is_changed = true;
    }
    return suite;
}


void cache_update(struct cache_store * store, struct source * source, struct test_suite * suite)
{
    struct cache_entry * entry = find_entry(store, source->filename);

    if (entry != NULL) {
        entry->suite = suite;
    }
}


void cache_save(struct cache_store * store, const char * path)
{
    struct writer writer;
    char * temporary_path;
    size_t temporary_path_size = strlen(path) + 32;
    uint32_t i, saved_count = 0;
    bool is_written;

    if (!store->is_changed) return;

    /* other testcalque processes may read the cache file at the same time, so it's replaced at once */
    temporary_path = cache_alloc(temporary_path_size);
    snprintf(temporary_path, temporary_path_size, "%s.%ld", path, (long) getpid());

    writer.file = fopen(temporary_path, "wb");
    if (writer.file == NULL) return;
    writer.hash = HASH_INITIAL_VALUE;

    for (i = 0; i < store->entry_count; ++i) {
        struct cache_entry * entry = &store->entries[i];

        if (should_be_saved(entry)) {
            ++saved_count;
        } else {
            entry->path = NULL;
        }
    }

    write_bytes(&writer, CACHE_MAGIC, CACHE_MAGIC_SIZE);
    write_uint32(&writer, CACHE_VERSION);
    write_uint32(&writer, saved_count);

    for (i = 0; i < store->entry_count; ++i) {
        if (store->entries[i].path != NULL) {
            write_entry(&writer, &store->entries[i]);
        }
    }

    is_written = !ferror(writer.file);
    if (fclose(writer.file) != 0 || !is_written || rename(temporary_path, path) != 0) {
        remove(temporary_path);
    }
}
