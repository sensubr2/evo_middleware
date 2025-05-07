/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : PCDB
*  File Name           :
*  Author              : Jithendra 
*  Creation Date       :
*
*  Description         : Internal Interface exposed by PCDB
*
******************************************************************************/
#ifndef _PCDB_GSA_PLUGIN_H_
#define _PCDB_GSA_PLUGIN_H_


#include "pcdbif.h"

PUBFUNC XSTATUS PCDB_Plugin_Register(void);
PUBFUNC XSTATUS PCDB_Plugin_Terminate(void);


#endif /* _PCDB_GSA_PLUGIN_H_ */

