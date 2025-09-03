/*****************************************************************************
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Btmanager                                           *
*  Task/Module Name    :  Bluetooth voice service                               *
*  File Name           :  btmvoiceservice.c                                        *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of bluetooth voice service handlings    *
*                                                                             *
*                                                                             *
******************************************************************************/
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h> /* pipe() */
#include <poll.h>
#include <stdint.h>
#include <string.h> /* memset() */
#include <sys/socket.h>
#include <sys/un.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/param.h>
#include <sys/ioctl.h>
#include <signal.h>

#include "type.h"

#include "ucos.h"
#include "ucos_ii.h"

#include "apitype.h"
#include "apidev.h"

#include "btmdebug.h"
#include "btmhci.h"

#define BTPROTO_HCI	1

struct hci_dev_req {
	uint16_t dev_id;
	uint32_t dev_opt;
};

/* Normally our adapter supported ROLESWITCH and SNIFF link policy. In that case, few headsets(Ex. motorola, Red Lemon) are remains in
   * slave defaultly while initiating connecton. So when rcu getting connected, rcu always remains master but if motorola 
   * getting connect, it switchng role to slave mode. So if rcu and motorola headset connected together, audio streaming is not proper.
   * We faced this issue in motorola heaset and Red Lemon speaker. All other headsets are remains in master mode only and streamming is proper.
   * So we decided to remove ROLESWITCH support from our adapter and also we changed link mode as master(which means, ask all incomming connection to become master).
   */
void BTMChangeLinkPolicyAndLinkMode(const char* ifname)
{
    struct hci_dev_info di;
    struct hci_dev_req dr;
    int ctl;

    do
    {
        di.dev_id = atoi(ifname);
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "ifname = %s dev_id = %d", ifname, di.dev_id));

        /* Open HCI socket  */
        if ((ctl = socket(AF_BLUETOOTH, SOCK_RAW, BTPROTO_HCI)) < 0)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Can't open HCI socket"));
            break;
        }

        if (ioctl(ctl, HCIGETDEVINFO, (void *) &di))
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Can't get device info"));
            break;
        }

        dr.dev_id = di.dev_id;
        dr.dev_opt = HCI_LP_SNIFF;

        if (ioctl(ctl, HCISETLINKPOL, (unsigned long) &dr) < 0)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Can't set link policy on hci%d: %s (%d)",dr.dev_id,strerror(errno), errno));
            break;
        }

        dr.dev_id = di.dev_id;
        dr.dev_opt = HCI_LM_MASTER;

        if (ioctl(ctl, HCISETLINKMODE, (unsigned long) &dr) < 0)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Can't set default link mode on hci%d: %s (%d)",dr.dev_id,strerror(errno), errno));
            break;
        }
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Successfully changed link policy and link mode"));
    }while(0);
    close(ctl);
}
