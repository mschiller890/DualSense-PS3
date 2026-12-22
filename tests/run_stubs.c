#include <stdio.h>

int run_tests(void);

int main(void)
{
	int line = run_tests();

	if (line) {
		fprintf(stderr, "FAIL test_bt_native.c:%d\n", line);
		return 1;
	}
	return 0;
}
