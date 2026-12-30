#ifndef JCUNIT_STOP_HANDLER_H
#define JCUNIT_STOP_HANDLER_H 1

#include <sys/types.h>

void stop_handler_install(void);

/* the group is killed when jcunit is stopped by a signal, 0 means no group */
void stop_handler_set_group(pid_t group);

/* the paths are removed when jcunit is stopped by a signal, they must stay valid until they are replaced */
void stop_handler_set_given_file(const char * filename);
void stop_handler_set_given_directory(const char * directory);

#endif /* JCUNIT_STOP_HANDLER_H */
