/**
 * @file       IPHelperMsgSocket.h
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2007
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       IPHELPER LIB Message Socket functions
 */
/* INCLUDE */
#include <asm/types.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include "IPHelperInt.h"

#include <asm/types.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>

/****************************************/
/**************** DEFINE ****************/
/****************************************/

#define SOCKET_BUFFER_SIZE    32768

/***************************************/
/************** VARIABLE ***************/
/***************************************/
extern uint32_t s_IPHelperSeqNumber;

/***************************************/
/**************** TYPES ****************/
/***************************************/

typedef void (*xnet_process_kernel_msg_t)(const struct nlmsghdr *msg, void *ptr);

typedef struct {
    int fd;
    struct sockaddr_nl src;
    uint32_t seq;
} nl_handle;

struct xnet_nlmsg {
    struct nlmsghdr      hdr;
    union {
        struct rtmsg     rt;
        struct nlmsgerr  err;
        struct ifaddrmsg ifa;
        struct rtgenmsg  gen;
        struct ndmsg     ndm;
    } msg_u;
    char                 buf[XNET_BUFSIZ];
};

/****************************************/
/*************** FUNCTION ***************/
/****************************************/
void xnet_socket_message_initialize(void);

void xnet_socket_message_terminate(void);

/****************************************/
/* Functions to add routing attritute   */
/* (struct rtattr) to either a msg      */
/* (struct nlmsghdr) or another one     */
/* (struct rtattr)                      */
/****************************************/

/*!
 * \brief
 *  Add a struct rtattr at this end of the msg.
 */
void IPHelperAddRtattr(
        struct nlmsghdr *n,
        size_t maxlen,
        uint8_t type,
        const void *data,
        size_t data_len);

/*!
 * \brief
 *  Add a struct rtattr into a master one.
 */
void IPHelperConcatenateRtattr(struct rtattr *rta,
        size_t maxlen,
        uint8_t type,
        const void *data,
        size_t data_len);

/****************************************/
/* Internal function to support         */
/* netlink message                      */
/****************************************/

/*!
 *\brief
 *  Create and bind to the netlink socket.
 *  So, the struct nl_handle nl_h is initialized(fd, src, pid, seq). 
 */
int32_t IPHelperMsgSocketOpen(
        nl_handle *nl_h,
        uint32_t groups);

/*!
 *\brief
 *  Close the netlink socket.
 *  The nl_h->fd is set to -1
 */
void IPHelperMsgSocketClose(nl_handle *nl_h);

/*!
 *\brief
 *  Send a message netlink for dst.
 *  The pid and the seq are managed by the function (unsed from the nl_handle).
 */
ssize_t IPHelperMsgSocketSendMessage(
        nl_handle *nl_h,
        struct sockaddr_nl *dst,
        struct nlmsghdr *nlmsg_h);

/*!
 *\brief
 *  Receive a message netlink from dst.
 *  The pid and the seq are managed by the function (unsed from the nl_handle).
 */
ssize_t IPHelperMsgSocketReceiveMessage(
        nl_handle *nl_h,
        struct sockaddr_nl *dst,
        const struct nlmsghdr *nlmsg_h);

int32_t xnet_receive_kernel_msg(
        nl_handle *nl_h,
        xnet_process_kernel_msg_t function,
        void *args,
        uint16_t expected_msg_type);

int nhIcmpv6SocketOpen(uint32_t if_index);

void nhIcmpv6SocketClose(int sockfd);

ssize_t nhIcmpv6SocketSendMessage(
    int sockfd, struct sockaddr_in6 *dst, uint8_t *buf, int bufLen);
