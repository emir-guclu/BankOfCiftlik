#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>

static int test_failures = 0;
static int test_total = 0;

#define CHECK(cond) do { \
    test_total++; \
    if (!(cond)) { \
        test_failures++; \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
    } \
} while (0)

#define CHECK_EQ_INT(actual, expected) do { \
    long long _a = (long long)(actual); \
    long long _e = (long long)(expected); \
    test_total++; \
    if (_a != _e) { \
        test_failures++; \
        printf("FAIL %s:%d: expected %lld, got %lld\n", __FILE__, __LINE__, _e, _a); \
    } \
} while (0)

#define TEST_SUMMARY() \
    do { \
        printf("%s: %d/%d checks passed\n", __FILE__, test_total - test_failures, test_total); \
        return test_failures == 0 ? 0 : 1; \
    } while (0)

#endif
