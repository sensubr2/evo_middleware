/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Stubs For Cores without HTTP & TCP/IP
*  Task/Module Name    :    System
*  File Name           :    ipstubs.c
*  Author              :    I.Bartlam
*  Originated          :
*
*  Description         :    Stubs for Cores that do not use HTTP and TCP/IP
*                      :    (i.e. Core types B & C)
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   MCKEER  $$Date:   Jun 09 2003 17:31:58  $
*
******************************************************************************/




/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "coresock.h"

/* Intermodule includes */
#include "ofs.h"
#include "ip_util.h"


STATUS IpIfaceInfo(IP_IF_INFO *pIpIfInfo)
{
    return OK;
}
