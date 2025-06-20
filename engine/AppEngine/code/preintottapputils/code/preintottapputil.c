/******************************************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2020                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name               :  AppEngine
 *  Task/Module Name           :  Pre-integrated OTT Application util
 *  File Name                  :  preintottapputil.c
 *  Author                     :  smarudhachalam
 *  Originated                 :
 *
 *  Description                : App Engine interface for Pre-Integrated OTT App
 *                               Utility Functionalities
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  smarudhachalam  $Date: 21-May-2020 $
 *
 *****************************************************************************/

/* Common Includes */
#include <stdbool.h>
#include <string.h>
#include <assert.h>

#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "transportstream.h"
#include "diagnostics.h"
#include "preintottapputil.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

/* For Logger */
#include "appenglog.h"

/* For Logger */
#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)  EPGE_PREINTOTTAPP_DBG(params)
#else
#define EPGE_DBG(params)
#endif

/* This check is added since not all projects have enabled SafeC Library */
#ifndef SAFEC_LIB_SUPPORT
#error "SAFEC Library Support not Enabled"
#endif


/*********************Static Variables ***************************************/

/*
 * Static Variable holding the Pre-Integrated OTT Application Count.
 */
static UBYTE f_ottapp_count = 0;

/*
 * Static Variable holding the Pre-Integrated OTT Application Diagnostics Info.
 */
static PREINTOTTAPPS_DIAG_INFO f_ottapps_diag_info[EPGE_MAX_PRE_INT_OTT_APPLICATION];


/*********************Static/Internal Functions ******************************/

static STATUS CopyPreIntOTTAppDiagInfo(_in_ const PREINTOTTAPPS_DIAG_INFO *const p_src_ottapps_diag_info,
                                                  _out_ PREINTOTTAPPS_DIAG_INFO* p_dest_ottapps_diag_info);

static void ClearPreIntOTTAppDiagInfo(_out_ PREINTOTTAPPS_DIAG_INFO* p_ottapps_diag_info);


/*********************External Functions Exposed******************************/

/******************************************************************************
 *  Function    : ENGAPIPreIntOTTAppUtilGetPreIntOTTAppCount
 *
 *  Description : Get the Pre-Integrated OTT Application Count
 *
 *  Parameters  : [OUT] p_ottapps_count: Indicates Pre-Integrated OTT App Count
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPreIntOTTAppUtilGetPreIntOTTAppCount(_out_ UBYTE* p_ottapps_count)
{
    STATUS ret_status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPreIntOTTAppUtilGetPreIntOTTAppCount: Entry"));

    /* Validate Input Parameters */
    if (NULL == p_ottapps_count)
    {
        EPGE_ERROR_DBG(("ENGAPIPreIntOTTAppUtilGetPreIntOTTAppCount Invalid Output Parameter"));
    }
    else
    {
        /* Update the Output Parameter Pre-Integrated OTT App Count */
        *p_ottapps_count = f_ottapp_count;
        ret_status = OK;
        EPGE_DBG(("Pre-Integrated OTT App Count Returned:[%d]", *p_ottapps_count));
    }

    EPGE_EXIT_DBG(("ENGAPIPreIntOTTAppUtilGetPreIntOTTAppCount: Exit"));

    return ret_status;
}

/******************************************************************************
 *  Function    : ENGAPIPreIntOTTAppUtilGetPreIntOTTAppDiagInfo
 *
 *  Description : Get the Pre-Integrated OTT Application Diagnostics info
 *
 *  Parameters  : [IN]  ottapp_index: Indicates Index of Pre-Integrated OTT App
 *              : [OUT] p_ottapps_diag_info: Indicates Pre-Integrated OTT App Diagnostics Info
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPreIntOTTAppUtilGetPreIntOTTAppDiagInfo(_in_ UBYTE ottapp_index,
                                                     _out_ PREINTOTTAPPS_DIAG_INFO* p_ottapps_diag_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPreIntOTTAppUtilGetPreIntOTTAppDiagInfo: Entry"));

    do
    {
        /* Validate Input Parameters */
        if (NULL == p_ottapps_diag_info)
        {
            EPGE_ERROR_DBG(("ENGAPIPreIntOTTAppUtilGetPreIntOTTAppDiagInfo Invalid Output Parameter"));
            break;
        }

        if ((EPGE_MAX_PRE_INT_OTT_APPLICATION <= ottapp_index) || (f_ottapp_count <= ottapp_index))
        {
            EPGE_ERROR_DBG(("ENGAPIPreIntOTTAppUtilGetPreIntOTTAppDiagInfo Invalid OTT App Index:[%d]", ottapp_index));
            break;
        }

        /* Copy PREINTOTTAPPS_DIAG_INFO into the Output Parameter */
        status = CopyPreIntOTTAppDiagInfo(&(f_ottapps_diag_info[ottapp_index]), p_ottapps_diag_info);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("Failed to do Copy Pre-Integrated OTT App Diag Info into the Output Parameter"));
            status = ERROR;
            break;
        }

        EPGE_DBG(("Pre-Integrated OTT App Diag Info for Index:[%d] is Name:[%s] Version:[%s] Metadata:[%s]", ottapp_index,
                  p_ottapps_diag_info->app_name, p_ottapps_diag_info->app_version, p_ottapps_diag_info->app_metadata));
    } while(false);

    EPGE_EXIT_DBG(("ENGAPIPreIntOTTAppUtilGetPreIntOTTAppDiagInfo: Exit"));

    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPreIntOTTAppUtilSetPreIntOTTAppCount
 *
 *  Description : Set the Pre-Integrated OTT Application Count
 *
 *  Parameters  : [IN]  ottapps_count: Indicates Pre-Integrated OTT App Count
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPreIntOTTAppUtilSetPreIntOTTAppCount(_in_ UBYTE ottapps_count)
{
    STATUS ret_status = OK;

    EPGE_ENTRY_DBG(("ENGAPIPreIntOTTAppUtilSetPreIntOTTAppCount: Entry"));

    if ((EPGE_MAX_PRE_INT_OTT_APPLICATION < ottapps_count) || (ottapps_count == 0))
    {
        EPGE_ERROR_DBG(("ENGAPIPreIntOTTAppUtilSetPreIntOTTAppCount Invalid OTT App Count:[%d]", ottapps_count));
        ret_status = ERROR;
    }
    else
    {
        /* Update Pre-Integrated OTT Application Count */
        f_ottapp_count = ottapps_count;
    }

    EPGE_EXIT_DBG(("ENGAPIPreIntOTTAppUtilSetPreIntOTTAppCount: Exit"));

    return ret_status;
}

/******************************************************************************
 *  Function    : ENGAPIPreIntOTTAppUtilSetPreIntOTTAppDiagInfo
 *
 *  Description : Set the Pre-Integrated OTT Application Diagnostics info
 *
 *  Parameters  : [IN] ottapp_index: Indicates Index of Pre-Integrated OTT App
 *              : [IN] p_ottapp_diag_info: Indicates Pointer to Pre-Integrated OTT App Diagnostics Info
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPreIntOTTAppUtilSetPreIntOTTAppDiagInfo(_in_ UBYTE ottapp_index,
                                                     _in_ const PREINTOTTAPPS_DIAG_INFO *const p_ottapp_diag_info)
{
    STATUS status = ERROR;
    UBYTE ottapp_clear_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIPreIntOTTAppUtilSetPreIntOTTAppDiagInfo: Entry"));

    if (NULL == p_ottapp_diag_info)
    {
        EPGE_ERROR_DBG(("ENGAPIPreIntOTTAppUtilSetPreIntOTTAppDiagInfo Invalid Input Parameter"));
    }
    else if ((EPGE_MAX_PRE_INT_OTT_APPLICATION <= ottapp_index) || (f_ottapp_count <= ottapp_index))
    {
        EPGE_ERROR_DBG(("ENGAPIPreIntOTTAppUtilSetPreIntOTTAppDiagInfo Invalid OTT App Index:[%d]", ottapp_index));
    }
    else
    {
        /* Update Pre-Integrated OTT App Diag Info into the Global Buffer */
        status = CopyPreIntOTTAppDiagInfo(p_ottapp_diag_info, &(f_ottapps_diag_info[ottapp_index]));
        if (OK != status)
        {
            EPGE_ERROR_DBG(("Failed to Copy Pre-Integrated OTT App Diag Info into the Global Buffer for Index:[%d]", ottapp_index));
            status = ERROR;

            /* Clear Previously Stored Pre-Integrated OTT App Diag Info in case of failure */
            for (ottapp_clear_index = 0; ottapp_clear_index <= f_ottapp_count; ottapp_clear_index++)
            {
                ClearPreIntOTTAppDiagInfo(&(f_ottapps_diag_info[ottapp_clear_index]));
            }
        }
        else
        {
            EPGE_DBG(("Set Pre-Integrated OTT App Diag Info for Index:[%d] with Name:[%s] Version:[%s] Metadata:[%s]",
                      ottapp_index, f_ottapps_diag_info[ottapp_index].app_name,
                      f_ottapps_diag_info[ottapp_index].app_version, f_ottapps_diag_info[ottapp_index].app_metadata));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIPreIntOTTAppUtilSetPreIntOTTAppDiagInfo: Exit"));

    return status;
}


/*********************Static/Internal Functions ******************************/

/******************************************************************************
 *  Function    : CopyPreIntOTTAppDiagInfo
 *
 *  Description : Copies the Pre-Integrated OTT App Diagnostics info from source to destination buffer
 *
 *  Parameters  : [IN]  p_src_ottapps_diag_info: Source Pre-Integrated OTT App Diagnostics Buffer
 *              : [OUT] p_dest_ottapps_diag_info: Destination Pre-Integrated OTT App Diagnostics Buffer
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
static STATUS CopyPreIntOTTAppDiagInfo(_in_ const PREINTOTTAPPS_DIAG_INFO *const p_src_ottapps_diag_info,
                                                  _out_ PREINTOTTAPPS_DIAG_INFO* p_dest_ottapps_diag_info)
{
    STATUS ret_status = ERROR;
    errno_t err_status = EINVAL;

    EPGE_ENTRY_DBG(("CopyPreIntOTTAppDiagInfo: Entry"));

    do
    {
        /* Individually perform memcpy for each members of PREINTOTTAPPS_DIAG_INFO */
        /* This is because Cisco Safe C library has limitation */
        err_status = memcpy_s((void*)(p_dest_ottapps_diag_info->app_name),
                              (rsize_t)ENG_MAX_PREINTOTTAPP_NAME_LENGTH,
                              p_src_ottapps_diag_info->app_name,
                              (rsize_t)ENG_MAX_PREINTOTTAPP_NAME_LENGTH);
        if (EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do memcpy for app_name"));
            break;
        }

        err_status = memcpy_s((void*)(p_dest_ottapps_diag_info->app_version),
                              (rsize_t)ENG_MAX_PREINTOTTAPP_VERSION_LENGTH,
                              p_src_ottapps_diag_info->app_version,
                              (rsize_t)ENG_MAX_PREINTOTTAPP_VERSION_LENGTH);
        if (EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do memcpy for app_version"));
            break;
        }

        err_status = memcpy_s((void*)(p_dest_ottapps_diag_info->app_metadata),
                              (rsize_t)ENG_MAX_PREINTOTTAPP_METADATA_LENGTH,
                              p_src_ottapps_diag_info->app_metadata,
                              (rsize_t)ENG_MAX_PREINTOTTAPP_METADATA_LENGTH);
        if (EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do memcpy for app_metadata"));
            break;
        }

        ret_status = OK;
    } while(false);

    EPGE_EXIT_DBG(("CopyPreIntOTTAppDiagInfo: Exit"));

    return ret_status;
}

/******************************************************************************
 *  Function    : ClearPreIntOTTAppDiagInfo
 *
 *  Description : Clears the Pre-Integrated OTT App Diagnostics info buffer
 *
 *  Parameters  : [OUT] p_ottapps_diag_info: Pre-Integrated OTT App Diagnostics Buffer to be cleared
 *
 *  Returns     : None
 *****************************************************************************/
static void ClearPreIntOTTAppDiagInfo(_out_ PREINTOTTAPPS_DIAG_INFO* p_ottapps_diag_info)
{
    errno_t err_status = EINVAL;

    EPGE_ENTRY_DBG(("ClearPreIntOTTAppDiagInfo: Entry"));

    do
    {
        /* Individually perform memset for each members of PREINTOTTAPPS_DIAG_INFO */
        /* This is because Cisco Safe C library has limitation */
        err_status = memset_s((void*)(p_ottapps_diag_info->app_name),
                              (rsize_t)ENG_MAX_PREINTOTTAPP_NAME_LENGTH,
                              0,
                              (rsize_t)ENG_MAX_PREINTOTTAPP_NAME_LENGTH);
        if (EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do memset for app_name"));
            break;
        }

        err_status = memset_s((void*)(p_ottapps_diag_info->app_version),
                              (rsize_t)ENG_MAX_PREINTOTTAPP_VERSION_LENGTH,
                              0,
                              (rsize_t)ENG_MAX_PREINTOTTAPP_VERSION_LENGTH);
        if (EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do memset for app_version"));
            break;
        }

        err_status = memset_s((void*)(p_ottapps_diag_info->app_metadata),
                              (rsize_t)ENG_MAX_PREINTOTTAPP_METADATA_LENGTH,
                              0,
                              (rsize_t)ENG_MAX_PREINTOTTAPP_METADATA_LENGTH);
        if (EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do memset for app_metadata"));
            break;
        }

    } while(false);

    EPGE_EXIT_DBG(("ClearPreIntOTTAppDiagInfo: Exit"));

    return;
}


