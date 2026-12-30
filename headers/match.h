#ifndef TESTCALQUE_MATCH_H
#define TESTCALQUE_MATCH_H 1

/*
 * Pattern matching with {{any}} placeholder support.
 * {{any}} matches zero or more characters in the actual string.
 * Returns 1 if pattern matches actual, 0 otherwise.
 */
int pattern_match(const char * pattern, unsigned int pattern_len,
                  const char * actual, unsigned int actual_len);

int pattern_ends_with_any(const char * pattern, unsigned int pattern_len);

#endif /* TESTCALQUE_MATCH_H */
