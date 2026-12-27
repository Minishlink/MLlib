#ifndef DEF_TEST_H
#define DEF_TEST_H

// Shared by the unit tests, on the computer, and those of the Wii.
// TEST(name) { CHECK(condition); } registers itself, no list to update.

#include <stdbool.h>

typedef struct Test {
	const char *name;
	void (*run)(void);
	struct Test *next;
} Test;

extern Test *tests;
extern int failures;

void reportFailure(const char *file, int line, const char *format, ...) __attribute__((format(printf, 3, 4)));

#define TEST(id) \
	static void test_##id(void); \
	static Test entry_##id = { #id, test_##id, 0 }; \
	__attribute__((constructor)) static void register_##id(void) { entry_##id.next = tests; tests = &entry_##id; } \
	static void test_##id(void)

#define CHECK(condition) \
	do { if(!(condition)) reportFailure(__FILE__, __LINE__, "%s", #condition); } while(0)

#define CHECK_EQUAL(actual, expected) \
	do { \
		long actual_ = (long)(actual), expected_ = (long)(expected); \
		if(actual_ != expected_) reportFailure(__FILE__, __LINE__, "%s is %ld, not %ld", #actual, actual_, expected_); \
	} while(0)

#endif
