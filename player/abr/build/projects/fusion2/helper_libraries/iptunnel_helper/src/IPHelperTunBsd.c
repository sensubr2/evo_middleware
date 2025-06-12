/**
 * @file       IPHelperInitBsd.c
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
 * @brief       IPHELPER LIB Init functions for BSD
 */
#include <nds/xnet.h>
#include <nds/xiptun.h>
#include <IPHelperTunInt.h>
#include <unistd.h>
#include <errno.h>

int xnet_ipdatagram_tunnel_open(void)
{
    int l_ret_fd = -1;
    IPLIB_ENTER(INFO, "xnet_ipdatagram_tunnel_open");
    IPLIB_ERROR(("Function not yet supported.\n"));
    IPLIB_RETURN(INFO, l_ret_fd);
}

void xnet_ipdatagram_tunnel_close(const int tunnelFd)
{
    IPLIB_ENTER(INFO, "xnet_ipdatagram_tunnel_close");
    if (tunnelFd >= 0)
        close(tunnelFd);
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
    int32_t l_ret = -1;
    IPLIB_ENTER(INFO, "xnet_ipdatagram_tunnel_get_if");
#ifdef DEBUG
    if (tunnelFd < 0)
    {
        IPLIB_ERROR(("Bad file descriptor.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if (ifName == NULL)
    {
        IPLIB_ERROR(("Not enough memory: ifName is NULL.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
#endif /* DEBUG */
    memset(ifName, 0, sizeof(*ifName));
    IPLIB_ERROR(("Function not yet supported.\n"));
#ifdef DEBUG
end:
#endif /* DEBUG */
    IPLIB_RETURN(INFO, l_ret);
}
