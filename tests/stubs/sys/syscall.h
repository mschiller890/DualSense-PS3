#ifndef DS45_TEST_SYSCALL_H
#define DS45_TEST_SYSCALL_H
#include <stdint.h>
extern uint64_t ds45_test_syscall_result;
uint64_t ds45_test_sc1(uint64_t, uint64_t);
uint64_t ds45_test_sc2(uint64_t, uint64_t, uint64_t);
uint64_t ds45_test_sc4(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
#define system_call_1(s,a) do { ds45_test_syscall_result = ds45_test_sc1((s),(a)); } while (0)
#define system_call_2(s,a,b) do { ds45_test_syscall_result = ds45_test_sc2((s),(a),(b)); } while (0)
#define system_call_4(s,a,b,c,d) do { ds45_test_syscall_result = ds45_test_sc4((s),(a),(b),(c),(d)); } while (0)
#define return_to_user_prog(type) return (type)ds45_test_syscall_result
#endif
