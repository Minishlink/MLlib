#include "check.h"

Test *tests;
int failures;

void reportFailure(const char *file, int line, const char *format, ...)
{
	char message[256];
	va_list arguments;
	va_start(arguments, format);
	vsnprintf(message, sizeof message, format, arguments);
	va_end(arguments);
	SYS_Report("MLTEST FAIL %s:%d: %s\n", strrchr(file, '/') ? strrchr(file, '/') + 1 : file, line, message);
	failures++;
}

u32 pixel(int x, int y)
{
	GX_DrawDone();
	return *(vu32*)(0xC8000000 | (y << 12) | (x << 2)) & 0xFFFFFF;
}

int main(int argc, char **argv)
{
	int count = 0;
	ML_Init();
	for(Test *test = tests; test; test = test->next, count++)
	{
		// The last name in the log is the test that crashed, if any
		SYS_Report("MLTEST run %s\n", test->name);
		test->run();
		ML_Refresh();
	}
	SYS_Report("MLTEST done: %d tests, %d failures\n", count, failures);
	ML_Exit();
	return 0;
}
