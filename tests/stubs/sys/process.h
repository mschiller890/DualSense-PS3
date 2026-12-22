#ifndef DS45_TEST_SYS_PROCESS_H
#define DS45_TEST_SYS_PROCESS_H

#include <stdint.h>

extern uint64_t p1;
uint64_t test_syscall1(uint64_t nr, uint64_t a);
uint64_t test_syscall3(uint64_t nr, uint64_t a, uint64_t b, uint64_t c);

#define system_call_1(nr, a) \
	do { p1 = test_syscall1((uint64_t)(nr), (uint64_t)(a)); } while (0)
#define system_call_3(nr, a, b, c) \
	do { p1 = test_syscall3((uint64_t)(nr), (uint64_t)(a), (uint64_t)(b), (uint64_t)(c)); } while (0)
#define return_to_user_prog(type) return (type)p1

#endif
