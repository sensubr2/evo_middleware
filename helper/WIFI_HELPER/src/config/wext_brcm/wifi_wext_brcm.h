/**
*   @file wifi_wext.h
*
*   Copyright (c) NDS Limited 2011
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*   property rights that may be incorporated with this material.
*
*
*/

#ifndef _WIFI_WEXT_H_
#define _WIFI_WEXT_H_




#include <net/if.h>
#include "nds/xwifi.h"
#include "wifi_handler.h"

/* Standard headers */
#include <sys/types.h>
#include <sys/ioctl.h>
#include <stdio.h>
#include <math.h>
#include <errno.h>
#include <fcntl.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>		/* gethostbyname, getnetbyname */
#include <net/ethernet.h>	/* struct ether_addr */
#include <sys/time.h>		/* struct timeval */
#include <unistd.h>

#include <net/if_arp.h>		/* For ARPHRD_ETHER */



//#include "../inc/wireless.h"
#include "wireless.h"
#include <wlioctl.h>


#ifdef __cplusplus
extern "C"	
{
#endif


struct WifiConfigOps;

extern struct WifiConfigOps *wifi_wext_initialize(int priority);

extern void wifi_wext_donothing(char *ifName);
extern void wifi_wext_associate_with_ap(char *ifName);
extern void wifi_wext_associated_with_ap(char *ifName);
extern void wifi_wext_check_if_associated(char *ifName);
extern void wifi_wext_disassociate_with_ap(char *ifName);
extern void wifi_wext_check_if_not_associated(char *ifName);
extern void wifi_wext_trigger_internal_scan(char *ifName);
extern void wifi_wext_disassociated_with_ap(char *ifName);

#define ETHER_TYPE_BRCM     0x886c      /* Broadcom Corp. */


#define WIFI_WEXT_BCM_ASSOCIATED        0x01
#define WIFI_WEXT_BCM_PORT_AUTHORIZED   0x02

#ifdef __cplusplus
};
#endif

#endif /*_WIFI_WEXT_H_ */

