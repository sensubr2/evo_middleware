/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core_4_0
*  Task/Module Name    :  system: NVRAM.
*  File Name           :  nvhdiwrp.c
*  Author              :  Karuppaiya.K
*  Originated          :  21/6/2010
*
*  Description         :  This file contains the wrapper function
*                         for HDI NVRAM read & write, for modularity
*                         & better readability.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   KaruppaiyaK  $$Date:   22 06 2010 15:51:24  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdinvram.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apinvram.h"
#include "apixdbg.h"

#ifdef NVRAM_MANAGER_SUPPORTED
#include "api_cmm.h"
#endif /* NVRAM_MANAGER_SUPPORTED */

/* Intermodule includes */
#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

#include "nvmcore.h"
#include "cmi_cmm.h"
#include "coredbg.h"

/* Static variable for NVM Mode so as to call appropriate HDI interface */
static BOOLEAN f_nvm_mode_xt = FALSE;


/************************************************************************************
 *  Function Name : NVM_ReadNvramWrapper
 *  Description   : Instead of calling HDIReadNvramXt or HDIReadNvram from
 *                  NVM_ReadNvram() we call this wrapper just to increase the
 *                  modularity and readability of the code.
 *
 *  Parameters    : Input : offset  - NVRAM data offset.
 *                        : length  - length of the data.
 *                        : *data_p - Pointer to space to write the nvm data.
 *
 *  Returns       : OK if nvm read was successful, otherwise returns NOT_OK.
 *
 ************************************************************************************/
STATUS NVM_ReadNvramWrapper(ULONG offset, ULONG length, UBYTE *data_p)
{
    HDI_STATUS status = OK;

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadNvramWrapper", \
        "offset[%u] length[%u] data_p[0x%X]\n", offset, length, data_p));

    if (TRUE == f_nvm_mode_xt)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadNvramWrapper", \
            "HDIReadNvramXt called\n"));

        status = HDIReadNvramXt(offset, length, data_p);

    }
    else
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadNvramWrapper", \
            "HDIReadNvram called\n"));

        status = HDIReadNvram((USHORT)offset, (USHORT)length, data_p);

    }

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_ReadNvramWrapper", \
        "status AF read[%u]\n", status));

    return ((STATUS) status);
}

/************************************************************************************
 *  Function Name : NVM_WriteNvramWrapper
 *  Description   : Instead of calling HDIWriteNvramXt or HDIWriteNvram from
 *                  NVM_WriteNvram() we call this wrapper just to increase the
 *                  modularity and readability of the code.
 *
 *  Parameters    : Input : offset  - NVRAM data offset.
 *                        : length  - length of the data.
 *                        : *data_p - Pointer to space to write the nvm data.
 *
 *  Returns       : OK if nvm write was successful, otherwise returns NOT_OK.
 *
 ************************************************************************************/
STATUS NVM_WriteNvramWrapper(ULONG offset, ULONG length, UBYTE *data_p)
{
    HDI_STATUS status = OK;

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteNvramWrapper", \
        "offset[%u] length[%u] data_p[%p]\n", offset, length, data_p));

    if (TRUE == f_nvm_mode_xt)
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteNvramWrapper", \
            "HDIWriteNvramXt called\n"));

        status = HDIWriteNvramXt(offset, length, data_p);

    }
    else
    {
        NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteNvramWrapper", \
            "HDIWriteNvram called\n"));

        status = HDIWriteNvram((USHORT) offset, (USHORT) length, data_p);

    }

    NVM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NVM_WriteNvramWrapper", \
        "status AF write[%u]\n", status));

    return ((STATUS) status);
}

/************************************************************************************
 *  Function Name : NVM_SetNVRAMMode
 *  Description   : To set the NVM mode so as to call appropriate HDI interface.
 *
 *  Parameters    : Input : TRUE  - Xt version HDI interface will be called.
 *                          FALSE - Existing interface will be called.
 *
 *  Returns       : None
 *
 ************************************************************************************/
void NVM_SetNVRAMMode(BOOLEAN mode)
{
    f_nvm_mode_xt = mode;
}

/************************************************************************************
 *  Function Name : NVM_GetNVRAMMode
 *  Description   : To get the NVM mode so as to call appropriate HDI interface.
 *
 *  Parameters    : None
 *
 *  Returns       : TRUE  - Xt version HDI interface will be called.
 *                  FALSE - Existing interface will be called.
 *
 ************************************************************************************/
BOOLEAN NVM_GetNVRAMMode(void)
{
    return f_nvm_mode_xt;
}
