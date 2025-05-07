/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _OS_COMMON_H_
#define _OS_COMMON_H_

/* 
 * Functions and prototypes common for the USBWare stack and the porting layer 
 */

#include <include/uw_compiler.h>
#include <include/uw_debug.h>
#include <include/uw_types.h>

#ifdef DEBUG 
# define jmalloc(a,b)           jmalloc_d(a, b, __FILE__, __LINE__)
# define jfree(a)               jfree_d(a, __FILE__, __LINE__)
void *jmalloc_d(uint32_t size, uint16_t flags, char *file, int32_t line);
void jfree_d(void *addr, char *file, int32_t line);
#elif defined(CONFIG_MEMPOOL)
# define jmalloc               jmemp_alloc
# define jfree                 jmemp_free
void *jmemp_alloc(uint32_t, uint16_t);
void jmemp_free(void *);
#else
# define jmalloc               os_malloc
# define jfree                 os_free
#endif
/*
#ifdef DEBUG
# ifdef CONFIG_PORT_NO_GET_CONTEXT
#  undef  DEBUG_SYNC
# else
#  define DEBUG_SYNC
# endif
#endif
*/
#ifndef SINGLE_THREADED

#ifdef DEBUG_SYNC
# define jsafe_enter()          jos_safe_enter_d(__FILE__, __LINE__)
# define jsafe_leave()          jos_safe_leave_d(__FILE__, __LINE__)
void jos_safe_enter_d(char *file, int line);
void jos_safe_leave_d(char *file, int line);
bool_t jos_safe_check(char *file, int line);
# define LOCK_CHECK             jos_safe_check(__FILE__, __LINE__)
#else
# define jsafe_enter            jos_safe_enter
# define jsafe_leave            jos_safe_leave
void jos_safe_enter(void);
void jos_safe_leave(void);
# define LOCK_CHECK  		do { } while (0)
#endif

#else
# define jsafe_enter()
# define jsafe_leave()
#endif

#ifdef DEBUG_SYNC
# define jcritical_enter()      jos_critical_enter_d(__FILE__, __LINE__)
# define jcritical_leave()      jos_critical_leave_d(__FILE__, __LINE__)
# define jcritical_check()      jos_critical_check_d(__FILE__, __LINE__)
void jos_critical_enter_d(char *file, int_t line);
void jos_critical_leave_d(char *file, int_t line);
uint_t jos_critical_check_d(char *file, int_t line);
#else
# define jcritical_enter        jos_critical_enter
# define jcritical_leave        jos_critical_leave
# define jcritical_check        jos_critical_check
void jos_critical_enter(void);
void jos_critical_leave(void);
uint_t jos_critical_check(void);
#endif

#endif

