/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _TEST_H_
#define _TEST_H_

#include <jos.h>
#include <test_list.h>

#ifdef CONFIG_TEST_DICT
# include <test_dict.h>
#endif

result_t test_init(void);
void test_uninit(void);

result_t test_run(uint32_t id, char *params);

#define DEVICE_ACTION_CONNECT 		1
#define DEVICE_ACTION_DISCONNECT 	2
result_t request_device_change(char *dev_name, int32_t action, char *params);

#endif

