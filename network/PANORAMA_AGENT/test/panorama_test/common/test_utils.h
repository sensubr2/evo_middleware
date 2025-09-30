#ifndef __TEST_UTILS_H__
#define __TEST_UTILS_H__

#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/ioctl.h>
#ifndef _DARWIN_C_SOURCE
#include <linux/if.h>
#endif

#include "bsd_list.h"

#define PAN_TEST_UTILS_OFFSET(_type, _field) (int)(&(((_type *)0)->_field))
#define sizeofield(_type, _field) sizeof(((_type *)0)->_field) 

unsigned PAN_TEST_UTILS_fnv_hash(void *key, int len);
int PAN_TEST_UTILS_get_ip(int ip_type, char *ifname, char *addr_ip);
int PAN_TEST_UTILS_get_ip_uint32(int ip_type, char *ifname, uint32_t *addr_ip);
int PAN_TEST_UTILS_get_ip_struct(int ip_type, char *ifname, struct in_addr *addr_ip);

#endif /* __TEST_UTILS_H__ */


