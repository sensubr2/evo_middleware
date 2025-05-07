/*****************************************************************************
*  Copyright (c) 2000 - 2005  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : NDS Core Middleware
*  Task/Module Name    : DVBSI: configure CMDC component
*  File Name           : core_configure_cmdc.c
*  Author              : Aravind T
*  Originated          : 26/11/11
*
*  Description         : This module is the interface to configure
*                        the CMDC component through core.
*                        CQ1112522
*
******************************************************************************

*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   ramaraom  $$Date:   Dec 10 2006 11:47:00  $
*
******************************************************************************/
#ifndef CORE_CMDC_CONFIGURE_INCLUDED
#define CORE_CMDC_CONFIGURE_INCLUDED

#if (defined(ENABLE_CMDC_SUPPORT) || defined(OCT_USED))
#define HTTP_DEFAULT_PROTOCOL "http"
STATUS CoreCreateServerURLfromOCT(OCT_SERVER_INFORMATION_EX  *oct_server_info_ex, UBYTE *url);
#endif /*ENABLE_CMDC_SUPPORT || OCT_USED */

#endif /* CORE_CMDC_CONFIGURE_INCLUDED */





