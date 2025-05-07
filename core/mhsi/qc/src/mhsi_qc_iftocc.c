/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Interface to CC / Query Controller
*  File Name                   : mhsi_qc_iftocc.c
*  Author                      : Srinivasa Gopala P K
*  Originated                  : 03/05/2010
*
*  Description                 : This source file contains interfaces provided
*                                to Content Controller.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdbool.h>
#include <string.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes  */
#include "binxml_api.h"
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"

extern bool g_mhsi_qc_service_cache_populated;

static MHSI_INT_STATUS MHSI_QC_UpdationCallback(
                                    MHSI_CC_UPDATED_FILE_INFO file_info);

/*******************************************************************************
 *  Function Name : MHSI_QC_HandleRunLevel
 ******************************************************************************/
 /*!
 *  @brief          This function is used to handle all run levels
 *
 *  @param[in]      run_level - Run Level
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_HandleRunLevel(
                                MHSI_API_RUN_LEVEL run_level)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_HandleRunLevel");
    MHSI_QC_LOG_FN_ENTRY();

    switch (run_level)
    {
        case MHSI_API_RUN_LEVEL_INITIALISE:
        {
            status = MHSI_CC_IFToQC_RegisterCallbackForFileUpdation(
                                (MHSI_CC_FILE_UPDATION_CALLBACK)MHSI_QC_UpdationCallback);
            MHSI_QC_FileSlot_Reset();
            if ((status = MHSI_QC_InitServiceLineUp()) == MHSI_INT_STATUS_OK)
            {
                (void)MHSI_QC_InitSearchTask();
                (void)MHSI_QC_InitBinXMLHelper();
                (void)MHSI_API_ClearServiceLineUp();
                MHSI_QC_InitSvcListSession();
                MHSI_QC_InitSvcGroupListSession();
            }
        }
        break;

        case MHSI_API_RUN_LEVEL_PREPARE:
        case MHSI_API_RUN_LEVEL_ACTIVE:
        case MHSI_API_RUN_LEVEL_PVR:
        case MHSI_API_RUN_LEVEL_STANDBY:
        {
            /* not handled */
        }
        break;

        case MHSI_API_RUN_LEVEL_SHUTDOWN:
        {
            (void)MHSI_QC_TermBinXMLHelper();
            (void)MHSI_QC_TermSearchTask();
            (void)MHSI_QC_RemoveServiceLineUp();
        }
        break;
        case MHSI_API_RUN_LEVEL_START:
        case MHSI_API_RUN_LEVEL_END:
        default:
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_HandleRunLevel Invalid Runlevel 0x%X",run_level));
        }
        break;
    }

    MHSI_QC_LOG_FN_EXIT(status);

    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_IFToCC_ReleaseFiles
 ******************************************************************************/
 /*!
 *  @brief          This function is used to release the requested file from
 *                  Content Controller. If the requested file cannot be released
 *                  a ASYNC status shall be returned.
 *
 *  @param[in]      number_of_files - Number of files to be released.
 *  @param[in]      file_list - Set of structures, which contain the name
 *                              and the type of the file to be realeased.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_IFToCC_ReleaseFiles(
                                        uint32_t number_of_files,
                                        const MHSI_QC_RELEASE_FILE_INFO* file_list)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t index_value;
    bool async = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_IFToCC_ReleaseFiles");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(MHSI_QC_IFTOCC_RELEASE_ALL_FILES == number_of_files)
        {
            status = MHSI_QC_DeleteDBList(MHSI_INT_FILE_TYPE_EVENT,
                MHSI_INT_STATUS_OK);

            if(MHSI_INT_STATUS_ASYNC == status )
            {
                async = (bool)true;
            }

            else if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_DeleteDBList failed."
                                   " file type: %d",MHSI_INT_FILE_TYPE_EVENT));
                break;
            }

            else
            {
                MHSI_QC_LOG_INFO2(("Event files released."));
            }

            status = MHSI_QC_DeleteDBList(MHSI_INT_FILE_TYPE_STRING,
                MHSI_INT_STATUS_OK);

            if(MHSI_INT_STATUS_ASYNC == status )
            {
                async = (bool)true;
            }

            else if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_DeleteDBList failed."
                                   " file type: %d",MHSI_INT_FILE_TYPE_STRING));
                break;
            }

            else
            {
                MHSI_QC_LOG_INFO2(("String files released."));
            }
            status = MHSI_QC_DeleteDBList(MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING,
                            MHSI_INT_STATUS_OK);

            if(MHSI_INT_STATUS_ASYNC == status )
            {
                async = (bool)true;
            }

            else if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_DeleteDBList failed."
                                   " file type: %d",MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING));
                break;
            }

            else
            {
                MHSI_QC_LOG_INFO2(("RMD String files released."));
            }

            status = MHSI_QC_Finalise_SLT();

            (void)MHSI_QC_DeleteDBList(MHSI_INT_FILE_TYPE_SERVICE,
                MHSI_INT_STATUS_OK);

            if(MHSI_INT_STATUS_ASYNC == status )
            {
                async = (bool)true;
            }

            else if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_Finalise_SLT failed."));
                break;
            }

            else
            {
                MHSI_QC_LOG_INFO2(("Service DB released."));
            }

            status = MHSI_QC_FinaliseGroupDB();

            if(MHSI_INT_STATUS_ASYNC == status )
            {
                async = (bool)true;
            }

            else if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_FinaliseGroupDB failed."));
                break;
            }

            else
            {
                MHSI_QC_LOG_INFO2(("Group DB released."));
            }

            status = MHSI_QC_ReleaseBinXMLFile(MHSI_INT_FILE_TYPE_EVENT_BINXML);
            if(MHSI_INT_STATUS_ASYNC == status )
            {
                async = (bool)true;
            }

            else if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_ReleaseBinXMLFile failed."
                           "file_type: %u", MHSI_INT_FILE_TYPE_EVENT_BINXML));
                break;
            }

            else
            {
                MHSI_QC_LOG_INFO2(("MHSI_QC_ReleaseBinXMLFile Event Binxml File Released"));
            }

            status = MHSI_QC_ReleaseBinXMLFile(MHSI_INT_FILE_TYPE_GROUP_BINXML);
            if(MHSI_INT_STATUS_ASYNC == status )
            {
                async = (bool)true;
            }

            else if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_ReleaseBinXMLFile failed."
                            "file_type: %u", MHSI_INT_FILE_TYPE_GROUP_BINXML));
                break;
            }

            else
            {
                MHSI_QC_LOG_INFO2(("MHSI_QC_ReleaseBinXMLFile Group Binxml File Released"));
            }

            status = MHSI_QC_ReleaseBinXMLFile(MHSI_INT_FILE_TYPE_CONTENT_BINXML);
            if(MHSI_INT_STATUS_ASYNC == status )
            {
                async = (bool)true;
            }

            else if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_ReleaseBinXMLFile failed."
                            "file_type: %u", MHSI_INT_FILE_TYPE_CONTENT_BINXML));
                break;
            }

            else
            {

                MHSI_QC_LOG_INFO2(("MHSI_QC_ReleaseBinXMLFile Content Binxml File Released"));
            }

            status = MHSI_QC_ReleaseBinXMLFile(MHSI_INT_FILE_TYPE_SERVICE_BINXML);
            if(MHSI_INT_STATUS_ASYNC == status )
            {
                async = (bool)true;
            }

            else if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_ReleaseBinXMLFile failed."
                            "file_type: %u", MHSI_INT_FILE_TYPE_SERVICE_BINXML));
                break;
            }

            else
            {

                MHSI_QC_LOG_INFO2(("MHSI_QC_ReleaseBinXMLFile Service Binxml File Released"));
            }

            status = MHSI_QC_ReleaseBinXMLFile(MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML);
            if(MHSI_INT_STATUS_ASYNC == status )
            {
                async = (bool)true;
            }

            else if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_ReleaseBinXMLFile failed."
                            "file_type: %u", MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML));
                break;
            }

            else
            {

                MHSI_QC_LOG_INFO2(("MHSI_QC_ReleaseBinXMLFile Service Group Binxml File Released"));
            }

            /* Once all the files are released, break from the loop. */
            break;

        }

        if(NULL == file_list)
        {
            MHSI_QC_LOG_ERROR(("file_list is Null."));
            break;
        }

        for(index_value = 0U; index_value < number_of_files; index_value++)
        {
            switch(file_list[index_value].file_type)
            {
                case MHSI_INT_FILE_TYPE_EVENT:
                case MHSI_INT_FILE_TYPE_STRING:
                case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                {
                    MHSI_QC_LOG_ERROR(("File to delete %s", file_list[index_value].file_name));

                    /* MHSI_QC_RemoveFromDBList clears and pops the DB slot.
                     * Hence lock create slot mutex so that if a creation is in progress,
                     * it completes before we try to remove it.
                     */
                    (void)MHSI_QC_LockCrtSlotMutex();

                    status = MHSI_QC_RemoveFromDBList(
                                    file_list[index_value].file_type,
                                    file_list[index_value].file_name,
                                    (bool)false,
                                    (bool)false);

                    (void)MHSI_QC_UnlockCrtSlotMutex();

                    if(MHSI_INT_STATUS_ASYNC == status)
                    {
                        MHSI_QC_AddFileToAsyncList(
                                    (char *)file_list[index_value].file_name,
                                    file_list[index_value].file_type);
                        async = (bool)true;
                    }
                    else if(status == MHSI_INT_STATUS_NOT_OK)
                    {
                        MHSI_QC_LOG_ERROR(("###########################################"));
                        MHSI_QC_LOG_ERROR(("PLs Suspect there could be context switch and look into logs"));
                        MHSI_QC_LOG_ERROR(("###########################################"));
                        status = MHSI_INT_STATUS_OK;
                    }
                    else
                    {
                        /*to avoid misra warning*/
                    }
                }
                break;

                case MHSI_INT_FILE_TYPE_SERVICE:
                {
                    status = MHSI_QC_Finalise_SLT();


                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_Finalise_SLT FAILED status = 0x%x",status));
                    }
                    else
                    {
                        /* MHSI_QC_RemoveFromDBList clears and pops the DB slot.
                         * Hence lock create slot mutex so that if a creation is in progress,
                         * it completes before we try to remove it.
                         */
                        (void)MHSI_QC_LockCrtSlotMutex();

                        status = MHSI_QC_RemoveFromDBList(
                                    file_list[index_value].file_type,
                                    file_list[index_value].file_name,
                                    (bool)false,
                                    (bool)false);

                        (void)MHSI_QC_UnlockCrtSlotMutex();

                        if(MHSI_INT_STATUS_ASYNC == status)
                        {
                            async = (bool)true;
                        }
                        else
                        {
                            MHSI_QC_LOG_INFO1(("Service DB released"));
                        }
                    }
                }
                break;

                case MHSI_INT_FILE_TYPE_GROUP:
                {
                    status = MHSI_QC_FinaliseGroupDB();

                    if(MHSI_INT_STATUS_ASYNC == status)
                    {
                        async = (bool)true;
                    }
                }
                break;

                default:
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                }
                break;
            }

            if(MHSI_INT_STATUS_NOT_OK == status)
            {
                MHSI_QC_LOG_FATAL(("A file could not be released."));
                break;
            }

        }

    }while(flag);

    /*
     * This condition should be outside inorder to return async to the caller if any
     * As the status is overwritten if it is in for loop itself.
     */
    if(MHSI_INT_STATUS_NOT_OK != status)
    {
        if(async)
        {
            status = MHSI_INT_STATUS_ASYNC;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UpdationCallback
 ******************************************************************************/
 /*!
 *  @brief          Callback function that is registered with Content controller
 *                  to get any notifications like acquisition,
 *                  updates to databases.
 *                  service and group databases shall be initialised only
 *                  on acquiry.
 *
 *  @param[in]      file_info - info pertaining to updated file.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UpdationCallback(
                                    MHSI_CC_UPDATED_FILE_INFO file_info)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UpdationCallback");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("file_type %d, file status %d.", file_info.mhsi_file_type, file_info.file_status));


    /*
     * All file types need to be notified for collected or updated.
     * But only event segments need deleted notification.
     */
    if((MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED == file_info.file_status) ||
       (MHSI_CC_FILE_COLLECTION_STATUS_UPDATED == file_info.file_status))
    {
        switch(file_info.mhsi_file_type)
        {
            case MHSI_INT_FILE_TYPE_EVENT:
            {
                if (true == MHSI_CFG_RetrieveIntermediateServDBInfo())
                {
                    MHSI_QC_REL_NotifyEventSegmentUpdate(&file_info);
                }
            }
            break;

            case MHSI_INT_FILE_TYPE_SERVICE:
            {
                (void)MHSI_QC_PopulateServiceCache();
#ifdef ENABLE_MOCK_FULL_STACK_IBSI
                (void)MHSI_QC_InitialiseGrpDB();
#endif
            }
            break;

            case MHSI_INT_FILE_TYPE_GROUP:
            {
                (void)MHSI_QC_InitialiseGrpDB();
            }
            break;

            case MHSI_INT_FILE_TYPE_EVENT_BINXML:
            case MHSI_INT_FILE_TYPE_GROUP_BINXML:
            case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
            {
                (void)MHSI_QC_ProcessBinXMLSchemaNSAFile(file_info.mhsi_file_type);
            }
            break;

            case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
            {
                (void)MHSI_QC_ProcessBinXMLSchemaNSAFile(file_info.mhsi_file_type);

                /* Populate intermediate service DB only after Service DB is acquired */
                if(g_mhsi_qc_service_cache_populated)
                {
                    (void)MHSI_QC_PopulateServiceCache();
                }
            }
            break;

            case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
            {
                (void)MHSI_QC_ProcessBinXMLSchemaNSAFile(file_info.mhsi_file_type);
            }
            break;

            default:
            break;
        }
    }
    else if ((MHSI_CC_FILE_COLLECTION_STATUS_DELETED == file_info.file_status) &&
             (MHSI_INT_FILE_TYPE_EVENT == file_info.mhsi_file_type))
    {
        if (true == MHSI_CFG_RetrieveIntermediateServDBInfo())
        {
            MHSI_QC_REL_NotifyEventSegmentUpdate(&file_info);
        }
    }
    else
    {
        /* nothing to do */
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

