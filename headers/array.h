#ifndef JCUNIT_ARRAY_H
#define JCUNIT_ARRAY_H 1

struct array
{
    void ** items;
    unsigned int count;
    unsigned int capacity;
};

void array_append(struct array * array, void * item);

#endif /* JCUNIT_ARRAY_H */
