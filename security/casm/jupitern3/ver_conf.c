/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CASM
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  ver_conf.c
*  Author              :  Andrew Boden
*  Originated          :  09 Jan 03
*
*  Description         :  Define the Jupiter Algorithm ID and version string
*
*  IMPORTANT =
*
*  This file controls the configuration of the verifier. Any changes
*  to this file should be reported to Oded Ofek [ NDC Jerusalem ]
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   ANDERSA  $$Date:   Jan 10 2003 10:37:44  $
*
******************************************************************************/
#include "type.h"

#if defined (DBS)
const int CUSTOMER_ID = 4;
static const char RcsId[] = "@@VerConfDBS@ObjectVer@0.0.1@@PRODUCT@ "__DATE__ "@";

#elif defined (CNS)
const int CUSTOMER_ID = 7;
static const char RcsId[] = "@@VerConfCNS@ObjectVer@0.0.1@@PRODUCT@ "__DATE__ "@";

#elif defined (NET)
const int CUSTOMER_ID = 4;
static const char RcsId[] = "@@VerConfNETSAT@ObjectVer@0.0.1@@PRODUCT@ "__DATE__ "@";

#elif defined (NAC)
const int CUSTOMER_ID = 1;
static const char RcsId[] = "@@VerConfNAC@ObjectVer@0.0.1@@PRODUCT@ "__DATE__ "@";
#else
/* no algorithm id defined */
#error ERROR no algorithm ID defined !!!!!!!!
#endif

