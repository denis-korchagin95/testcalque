#ifndef TESTCALQUE_ERRORS_H
#define TESTCALQUE_ERRORS_H 1

#include <setjmp.h>

struct source_position
{
    const char * filename;
    unsigned int line;
};

/* if it's set, an error in a test file is printed and the control returns there, otherwise the program exits */
extern jmp_buf * source_error_handler;

void testcalque_fatal_error(const char * fmt, ...);
void testcalque_source_error(struct source_position position, const char * fmt, ...);
void testcalque_unreadable_source_error(const char * filename, int system_error);

#endif /* TESTCALQUE_ERRORS_H */
