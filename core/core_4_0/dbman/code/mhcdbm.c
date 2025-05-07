/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.5
*  Task/Module Name    :  DBManager: MHC DB Manager Interface
*  File Name           :  mhcdbm.c
*  Author              :  Ramesh babu P
*  Originated          :  15/02/09
*
*  Description         :  Interface to be used by MHC task to enable and
*                         disable the acquisition of MHC tables in DBM.
*
******************************************************************************/

#include "stdint.h"
#include "stdbool.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apimhc.h"
#include "apisvm.h"
#include "system_common.h" /* ULive00789548 */
#include "sfm_api.h"

/* Intermodule includes */
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"


/**************************************************************************************
*
*  Function Name  :MHCEnableModuleAcquisition
*  Description    :This function is used to collect MHC module sections with
*                  aquisition parameters like PID, Table Id, Module Id and Appication id.
*
*  Param[IN]      :xconnection - Demux selection for filtering based on xconnection
*  Param[IN]      :pid - requested module present in this pid
*  Param[IN]      :table_id - MHC Table id.
*  Param[IN]      :application_id - requested module's application id
*  Param[IN]      :module_id - requested module id
*  Param[IN]      :version_number - For normal aquisition version number will be
*                  invalid, if version number is valid then it is for monitoring,
*  Param[IN]      :module_time_out - To handle module collection timeout case.
*  Param[IN]      :user_tag - user_tag will be passed to DBE, when section
*                  is acquired we should get same user_tag in the section acquired callback.
*  Param[OUT]     :request_handle - For each module section request DBE should give
*                  unique request_handle, when section acquired for that module this handle
*                   should be given in callback.
*  Param[IN]      :MHCSectionListener - This listener has to be called for each section
*                  acquired.
*
*  Changes        :None
*  Returns        :STATUS OK, NOT_OK
*
 *************************************************************************************/
/* ULive00789548 - To return proper value */
ULONG MHC_EnableModuleAcquisition(
            MHC_SECTION_ACQUISITION_PARAMS * acquisition_params,
            ULONG       *request_handle)
{
    DBM_PL_ENABLE_MHC ev_pl;
    DBM_PL_SYNC_RETURN ret_pl;
    STATUS status;
    ULONG mhc_status = ERROR;
    ULONG ret_ev;

    ev_pl.xconnection           = acquisition_params->xconnection;
    ev_pl.pid                   = acquisition_params->pid;
    ev_pl.table_id              = acquisition_params->table_id;
    ev_pl.application_id        = acquisition_params->application_id;
    ev_pl.module_id             = acquisition_params->module_id;
    ev_pl.version_number        = acquisition_params->version_number;
    ev_pl.user_tag              = acquisition_params->user_tag;
    ev_pl.mhc_section_listener  = acquisition_params->mhc_section_listener;
    ev_pl.open_filter_mode = acquisition_params->open_filter_mode;

    /* CQ 1507084: Moved to EnableServiceMHC  to do it from dbman context */
    /* Needs to be sync as we are getting request handle from DBMAN */
    status = OSQEasyPostSyncTimeout(&ev_pl,
                           sizeof(ev_pl),
                           DBM_EV_QUEUE,
                           MHC_TASK,
                           DBM_TASK,
                           DBM_EV_ENABLE_MHC,
                           &ret_ev,
                           &ret_pl,
                           sizeof(ret_pl),
                           OS_NO_TIMEOUT);

    if(status == OK)
    {
        if(ret_pl.status == MHC_INVALID_XCONNECTION)
        {
            mhc_status = SFM_API_STATUS_INVALID_MC_HANDLE;
        }
        else
        {
            mhc_status = ret_pl.status;
            *request_handle =(ULONG )ret_pl.handle;
        }
    }

    return(mhc_status);
}


/**************************************************************************************
 *
 *  Function Name  :MHC_DisableModuleAcquisition
 *  Description    :This function is used to disable the module Acquisition
 *
 *  Param[IN]      :xconnection - used in module enabling
 *  Param[IN]      :request_handle - Is used to find module and disable the section acquisition.
 *
 *  Changes        :None
 *  Returns        :STATUS OK, NOT_OK
 *
*************************************************************************************/\
STATUS MHC_DisableModuleAcquisition (
                XCONNECTION     xconnection,
                ULONG           request_handle )
{
    DBM_PL_DISABLE_MHC mhc_ev_pl;
    DBM_PL_SYNC_RETURN ret_pl;
    STATUS status;
    STATUS mhc_status = ERROR; /* Was DBMERROR */
    ULONG ret_ev;

    mhc_ev_pl.xconnection = xconnection;
    mhc_ev_pl.request_handle = request_handle;

    status = OSQEasyPostSyncTimeout(&mhc_ev_pl,
                           sizeof(mhc_ev_pl),
                           DBM_EV_QUEUE,
                           MHC_TASK,
                           DBM_TASK,
                           DBM_EV_DISABLE_MHC,
                           &ret_ev,
                           &ret_pl,
                           sizeof(ret_pl),
                           OS_NO_TIMEOUT);

    if(status == OK)
    {
        mhc_status = ret_pl.status;
    }
    return(mhc_status);
}

/**************************************************************************************
 *
 *  Function Name  :MHC_FreeSectionMemory
 *  Description    :This function is used to free the MHC module section memory
 *
 *  Param[IN]      :section_data - section data given to MHC when MHC module section
 *                  acquired.
 *
 *  Changes        :Frees the section memory
 *  Returns        :NONE
 *
 *************************************************************************************/

void MHC_FreeSectionMemory(void* section_data)
{
    SECTION *section;

    section = (SECTION *)section_data;
    /* Move to the start of the header from the section data*/
    section--;

    MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MHCFreeSectionMemory", "MHC_DBG Free Section %X %X", section_data, section));

    (void)FreeSectionBuffer(section);
}


