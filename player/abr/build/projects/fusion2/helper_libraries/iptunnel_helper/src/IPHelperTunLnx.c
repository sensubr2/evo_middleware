/**
 * @file       IPHelperInitLnx.c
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
 * @brief       IPHELPER LIB Init functions for Linux
 */
#include <nds/xnet.h>
#include <nds/xiptun.h>
#include <IPHelperTunInt.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <linux/if_tun.h>
#ifndef __USE_MISC
#include <linux/if.h>
#endif /* __USE_MISC */

struct xnet_ifname_socket {
    struct xnet_ifname_socket *next;
    int socket;
    XNetIfName ifName;
} xnet_ifname_socket;
    
static struct xnet_ifname_socket *xnet_xis_list_hdr = NULL;

/**
* @brief IPTUNNEL Helper baseline Version
*/
#define IPTUNNEL_HELPER_VERSION "OS1.0.5REL"

/**
 * * @brief Date on which the baseline was released (DD/MM/YYYY)
 * */
#define DATE_OF_RELEASE "07/Feb/2012"

int xnet_ipdatagram_tunnel_open(void)
{
    int l_ret_fd = -1, l_err = 0;
    struct ifreq ifr;

    IPLIB_ENTER(INFO, "xnet_ipdatagram_tunnel_open");
    RESET_ERRNO();

    IPLIB_INFO(("------------------------------------------------------------------------- \n"));
    IPLIB_INFO(("IPTUNNEL_HELPER Baseline: [%s], Date of Release: [%s] \n",IPTUNNEL_HELPER_VERSION,DATE_OF_RELEASE));
    IPLIB_INFO(("------------------------------------------------------------------------- \n"));

    if ((l_ret_fd = open("/dev/net/tun", O_RDWR)) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char msg_err[XNET_STRERROR_R_BUFFER_SIZE];

        memset(msg_err, 0, sizeof(msg_err));
        strerror_r(errno, msg_err, sizeof(msg_err));
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("Can't open the tun device: %s(%u).\n",
                      msg_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        KEEP_FIRST_ERRNO();
        l_ret_fd = -1;
        goto end;
    }

    memset(&ifr, 0, sizeof(ifr));
    /* Flags: IFF_TUN   - TUN device (no Ethernet headers) (POINTOPOINT interface) 
     *        IFF_TAP   - TAP device (BROADCAST interface) 
     *
     *        IFF_NO_PI - Do not provide packet information  
     */ 
    ifr.ifr_flags = (int16_t)((uint16_t)IFF_TUN | (uint16_t)IFF_NO_PI); 

    if ( (l_err = ioctl(l_ret_fd, TUNSETIFF, (void *) &ifr)) == -1)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char msg_err[XNET_STRERROR_R_BUFFER_SIZE];

        memset(msg_err, 0, sizeof(msg_err));
        strerror_r(errno, msg_err, sizeof(msg_err));
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("Error when set the interface flags ; ioctl return %s: %s(%u).\n",
                      l_err, msg_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        KEEP_FIRST_ERRNO();
        close(l_ret_fd);
        KEEP_FIRST_ERRNO();
        l_ret_fd = -1;
    }
    else
    {
        struct xnet_ifname_socket *l_xis = 
            (struct xnet_ifname_socket *)IPLIB_MALLOC(sizeof(*l_xis));
        KEEP_FIRST_ERRNO();
        if (l_xis == NULL)
        {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            KEEP_LAST_ERRNO();
            char msg_err[XNET_STRERROR_R_BUFFER_SIZE];

            memset(msg_err, 0, sizeof(msg_err));
            strerror_r(errno, msg_err, sizeof(msg_err));
            RESTORE_LAST_ERRNO_UNCOND();
            IPLIB_ERROR(("Can't allocate struct xnet_ifname_socket: %s(%u).\n",
                         msg_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            close(l_ret_fd);
            KEEP_FIRST_ERRNO();
            l_ret_fd = -1;
        }
        else
        {
            IPLIB_MESSAGE(("The interface name is %s.\n", ifr.ifr_name));
            l_xis->next = xnet_xis_list_hdr;
            l_xis->socket = l_ret_fd;
            strncpy(l_xis->ifName, ifr.ifr_name, sizeof(l_xis->ifName));
            xnet_xis_list_hdr = l_xis;
        }
    }
end:
    IPLIB_RETURN(INFO, l_ret_fd);
}

void xnet_ipdatagram_tunnel_close(const int tunnelFd)
{
    IPLIB_ENTER(INFO, "xnet_ipdatagram_tunnel_close");
    RESET_ERRNO();
    if (tunnelFd >= 0)
    {
        /*
         * In order to avoid to manage the first case as a special one,
         * we manage pointer to pointer to element.
         * Indeed, the first element of the structure xnet_ifname_socket
         * is a pointer to the next xnet_ifname_socket. So, the structure
         * is a pointer to it-self. We manage the next element by this way
         * by the same way as the first element xnet_xis_list_hdr.
         */
        struct xnet_ifname_socket **l_xis = &xnet_xis_list_hdr;
        IPLIB_TRACE(("Enter in the loop: %p.\n", *l_xis));
        while ((*l_xis) != NULL)
        {
            IPLIB_TRACE(("*l_xis->socket = %li.\n", (*l_xis)->socket));
            IPLIB_TRACE(("*l_xis->ifName = %s.\n", (*l_xis)->ifName));
            if ((*l_xis)->socket == tunnelFd)
            {
                break;
            }
            l_xis = &((*l_xis)->next);
            IPLIB_TRACE(("Go to the next: %p.\n", l_xis!=NULL?(*l_xis):NULL));
        }
        IPLIB_TRACE(("End the loop: %p.\n", (*l_xis)));
        if ((*l_xis) != NULL)
        {
            struct xnet_ifname_socket *l_keep = (*l_xis);
            IPLIB_TRACE(("Free the following element:\n"));
            IPLIB_TRACE(("*l_xis->socket = %li.\n", (*l_xis)->socket));
            IPLIB_TRACE(("*l_xis->ifName = %s.\n", (*l_xis)->ifName));
            (*l_xis) = (*l_xis)->next;
            IPLIB_FREE(l_keep);
        }
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        else
            IPLIB_TRACE(("No struct xnet_ifname_socket to free !?!\n"));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL */
        close(tunnelFd);
        KEEP_FIRST_ERRNO();
    }
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
    else
        IPLIB_ERROR(("Bad file descriptor.\n"));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */

    IPLIB_VOID_RETURN(INFO);
}

int32_t xnet_ipdatagram_tunnel_get_if(
        const int tunnelFd,
        XNetIfName * const ifName)
{
    int32_t l_ret = 0;
    struct xnet_ifname_socket *l_xis = xnet_xis_list_hdr;

    IPLIB_ENTER(INFO, "xnet_ipdatagram_tunnel_get_if");
    RESET_ERRNO();
#ifdef DEBUG
    if (tunnelFd < 0)
    {
        IPLIB_ERROR(("Bad file descriptor.\n"));
        errno = EINVAL;
        KEEP_FIRST_ERRNO();
        l_ret = -1;
        goto end;
    }
    if (ifName == NULL)
    {
        IPLIB_ERROR(("Not enough memory: ifName is NULL.\n"));
        errno = ENOMEM;
        KEEP_FIRST_ERRNO();
        l_ret = -1;
        goto end;
    }
#endif /* DEBUG */
    memset(ifName, 0, sizeof(*ifName));
    IPLIB_TRACE(("Enter in the loop: %p.\n", l_xis));
    while (l_xis != NULL)
    {
        IPLIB_TRACE(("l_xis->socket = %li.\n", l_xis->socket));
        IPLIB_TRACE(("l_xis->ifName = %s.\n", l_xis->ifName));
        if (l_xis->socket == tunnelFd)
        {
            break;
        }
        l_xis = l_xis->next;
        IPLIB_TRACE(("Go to the next: %p.\n", l_xis));
    }
    if (l_xis != NULL)
    {
        strncpy(*ifName, l_xis->ifName, sizeof(*ifName));
        IPLIB_MESSAGE(("The interface name is %s.\n", l_xis->ifName));
    }
    else
    {
        l_ret = -1;
        IPLIB_MESSAGE(("Can't find the opened socket and so the interface name.\n"));
    }
#ifdef DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);
}
