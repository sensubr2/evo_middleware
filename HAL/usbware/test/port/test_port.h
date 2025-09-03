/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _TESTS_PORT_H_
#define _TESTS_PORT_H_

#include <test_param.h>

DEC_TEST(port_stdlib_memcmp);
DEC_TEST(port_stdlib_memcmp_identical);
DEC_TEST(port_stdlib_memcmp_bigger);
DEC_TEST(port_stdlib_memcmp_smaller);
DEC_TEST(port_stdlib_memcmp_zero);
DEC_TEST(port_stdlib_memcpy);
DEC_TEST(port_stdlib_memcpy_zero);
DEC_TEST(port_stdlib_memset);
DEC_TEST(port_stdlib_strcmp);
DEC_TEST(port_stdlib_strcmp_identical);
DEC_TEST(port_stdlib_strcmp_bigger);
DEC_TEST(port_stdlib_strcmp_smaller);
DEC_TEST(port_stdlib_strcmp_bigger_same);
DEC_TEST(port_stdlib_strcmp_smaller_same);
DEC_TEST(port_stdlib_strncmp);
DEC_TEST(port_stdlib_strncmp_identical);
DEC_TEST(port_stdlib_strncmp_large_size);
DEC_TEST(port_stdlib_strncmp_same_sub);
DEC_TEST(port_stdlib_strncmp_bigger);
DEC_TEST(port_stdlib_strncmp_smaller);
DEC_TEST(port_stdlib_strncmp_emtpy_non_empty);
DEC_TEST(port_stdlib_strncmp_emtpy_non_empty_second);
DEC_TEST(port_stdlib_strncmp_emtpy);
DEC_TEST(port_stdlib_strncmp_zero_size);
DEC_TEST(port_stdlib_strlen);
DEC_TEST(port_stdlib_strlen_empty);
DEC_TEST(port_stdlib_strcpy);
DEC_TEST(port_stdlib_strcpy_empty);
DEC_TEST(port_stdlib_strlcpy);
DEC_TEST(port_stdlib_strlcpy_less);
DEC_TEST(port_stdlib_strlcpy_more);
DEC_TEST(port_stdlib_sprintf);
DEC_TEST(port_stdlib_sprintf_format);
DEC_TEST(port_stdlib_snprintf);
DEC_TEST(port_stdlib_snprintf_format);
DEC_TEST(port_stdlib_snprintf_zero);
DEC_TEST(port_stdlib_snprintf_less);			

DEC_TEST(port_sync_delay_us);
DEC_TEST(port_sync_delay_ms);
DEC_TEST(port_sync_delay_ms_short);
#ifndef SINGLE_THREADED
DEC_TEST(port_sync_msleep);
DEC_TEST(port_sync_msleep_zero);
DEC_TEST(port_sync_thread_create);
DEC_TEST(port_sync_wakeup);
DEC_TEST(port_sync_multi_threads_wake);
DEC_TEST(port_sync_wake_before_msleep);
DEC_TEST(port_sync_wakeup_rc);
DEC_TEST(port_sync_mutex);
#endif
DEC_TEST(port_sync_critical);
DEC_TEST(port_sync_task_suite);
DEC_TEST(port_sync_task_init);
DEC_TEST(port_sync_task_schedule);
DEC_TEST(port_sync_task_schedule_zero);
DEC_TEST(port_sync_task_schedule_again);
DEC_TEST(port_sync_task_once);
DEC_TEST(port_sync_task_stop);
DEC_TEST(port_sync_task_stop_running);
DEC_TEST(port_sync_task_uninit);

DEC_TEST(port_mem_malloc);
DEC_TEST(port_mem_free);
DEC_TEST(port_mem_dma_alloc);
DEC_TEST(port_mem_dma_free);
DEC_TEST(port_mem_malloc_large);
DEC_TEST(port_mem_dma_alloc_large);
DEC_TEST(port_mem_malloc_mzero);
DEC_TEST(port_mem_dma_alloc_mzero);
DEC_TEST(port_mem_malloc_rand);
DEC_TEST(port_mem_dma_alloc_rand);
DEC_TEST(port_mem_dma_alloc_dummy);
DEC_TEST(port_mem_dma_alloc_reuse);
DEC_TEST(port_mem_dma_alloc_page_boundry);
DEC_TEST(port_mem_dma_alloc_align_64);
DEC_TEST(port_mem_dma_alloc_align_1024);
DEC_TEST(port_mem_dma_alloc_cachable);

DEC_TEST(port_stdlib_suite);
DEC_TEST(port_sync_suite);
DEC_TEST(port_mem_suite);

DEC_TEST(port_suite);

#endif

