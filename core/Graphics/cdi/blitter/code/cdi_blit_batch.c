/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  DV3 -
*  File Name           : cdi_blit_list.c
*  Author              :  Uvaraja P
*  Originated          :
*
*  Description         :  Batch blit executing APIs.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:    $$Date:    $
*
******************************************************************************/

#include <string.h> /*memset*/
#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include <common.h> /*Required for real function*/
#include <fcntl.h>/*Required for real function*/
#include <errno.h> /*Required for real function*/
#include <blitter.h>
#include "davincidebug.h" /*GRAPHICS_CDI_DEBUG_OUTPUT*/
#include "cdi_config.h"
#include "cdi.h" /*CDI_OK*/
#include "cdi_blitter.h" /*BLITTER PRTOTYPE*/
#include "blit_init.h"
#include "blit_list.h"


int32_t Blitter_BatchBegin (void)
{
    int32_t status = BLITTER_ERR_OK;

    DBG((CVR_API, MOD_DAL, "Enter \n"));
    /* Lock mutex and do the job */
    Blitter_APILock(0);
    status = BatchList_BeginActiveList();
    status = Blitter_Convert2CDIErrorCode(status);

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t Blitter_BatchEnd(void)
{
    int32_t status = BLITTER_ERR_FAILED;

    DBG((CVR_API, MOD_DAL, "Enter \n"));
    /* Lock mutex and do the job */
    Blitter_APILock(0);
    status = BatchList_ExecuteList();
    status = Blitter_Convert2CDIErrorCode(status);

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return status;

}

BOOLEAN Blitter_IsBatchBlitBegin (void)
{
    BOOLEAN isBegin = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));
    /*Blitter_APILock(0);*/
    isBegin = BlitterList_IsBegin();
    /*Blitter_APIUnLock();*/
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isBegin;
}

int32_t Blitter_ExecutePartialBatchList(void)
{
    int32_t status = BLITTER_ERR_OK;

    DBG((CVR_API, MOD_DAL, "Enter \n"));
    Blitter_APILock(0);

    status = BatchList_ExecutePartialList();

    status = Blitter_Convert2CDIErrorCode(status);

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

