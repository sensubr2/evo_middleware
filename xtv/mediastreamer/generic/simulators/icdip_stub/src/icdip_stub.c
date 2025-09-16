/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
 * simulator of iCDIP proxy. Used the media stream internal cdi proxy stub
 * which is implemented in the cdi_proxy_stub.c file.
 */

#include "cdi_proxy.h"
#include "cdi_proxy_stub.h"

/*===========================================================================*/
int iCDIP_open (const char *pathname, int flags)
{
    return CDI_PROXY_STUB_Open(pathname, flags);
}


/*===========================================================================*/
int iCDIP_close (int h_device)
{
    return CDI_PROXY_STUB_Close(h_device);
}


/*===========================================================================*/
int iCDIP_ioctl_immediate (int h_device, int request, void *data)
{
    return -1;
}

/*===========================================================================*/
int iCDIP_ioctl_wait (int h_device, int request, void *data)
{
    return CDI_PROXY_STUB_IoctlWait(h_device, request, data);
}
