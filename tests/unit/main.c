#include "../test.h"
#include "fakes.h"

Test *tests;
int failures;

void reportFailure(const char *file, int line, const char *format, ...)
{
	va_list arguments;
	va_start(arguments, format);
	printf("FAIL %s:%d: ", file, line);
	vprintf(format, arguments);
	printf("\n");
	va_end(arguments);
	failures++;
}

int main(void)
{
	int count = 0;
	for(Test *test = tests; test; test = test->next, count++)
	{
		int before = failures;
		resetFakes();
		test->run();
		if(failures > before) printf("FAIL %s\n", test->name);
	}
	if(!failures) printf("ok: %d tests\n", count);
	return failures > 0;
}
