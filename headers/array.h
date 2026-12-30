#ifndef TESTCALQUE_ARRAY_H
#define TESTCALQUE_ARRAY_H 1

struct array
{
    void ** items;
    unsigned int count;
    unsigned int capacity;
};

void array_append(struct array * array, void * item);

#endif /* TESTCALQUE_ARRAY_H */
