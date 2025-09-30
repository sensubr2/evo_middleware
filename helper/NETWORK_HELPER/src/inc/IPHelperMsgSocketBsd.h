#ifndef _XNET_MSG_SOCKET_H_
#define _XNET_MSG_SOCKET_H_
#include <BSD/net/route.h>

extern uint32_t s_IPHelperSeqNumber;

#define ROUNDUP(a) \
    ((a) > 0 ? (1 + (((a) - 1) | (sizeof(long) - 1))) : sizeof(long))
#define ADVANCE(x, n) (x += ROUNDUP((n)->sa_len))

void print_msg(struct rt_msghdr *, uint16_t);

int32_t xnet_socket_message_initialize(void);

int32_t xnet_socket_message_terminate(void);

int xnet_get_route_message_socket(void);
#endif /* _XNET_MSG_SOCKET_H_ */
