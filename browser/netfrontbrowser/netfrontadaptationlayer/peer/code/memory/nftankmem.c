/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :
*  File Name           :  nftankmem.c
*  Author              :  saravananr
*
*  Description         :  NetFront Memory Peer
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>

#include "type.h"

#include "nfengine_intf.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "api_dvci.h"

#include "netappdef.h"
#include "nfmem.h"

#include "netfrontdebug.h"


#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_MEMORY_DBG(params)
#else
    #define NF_DBG(params)
#endif

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
/* Allocation of memory will be managed by nfmem for both alt alt and tank
   No need to allocate memory here, as it will be already available
*/
void* NFTANKMEM_TankMalloc(slim_int in_size)
{
    void* ptr = NULL;

    ptr = NFMEM_GetMemoryBasePtr();

    return ptr;
}

void NFTANKMEM_TankFree(void *in_p)
{
    NF_DBG(("NFTANKMEM_TankFree: Free called"));
}

#ifdef SLIM_CONFIG_MOD_MEMORY
void* NFTANKMEM_TankRealloc(void *in_p, slim_int in_size)
{
    NF_FATAL_DBG(("NFTANKMEM_TankRealloc: Not Implemented !!! \n"));
    return in_p;
}

slim_int NFTANKMEM_GetSubTankSize(void)
{
    return 0;
}
#endif /* SLIM_CONFIG_MOD_MEMORY */
#endif /* !SLIM_CONFIG_MEMORY_ALTERNATIVE */
