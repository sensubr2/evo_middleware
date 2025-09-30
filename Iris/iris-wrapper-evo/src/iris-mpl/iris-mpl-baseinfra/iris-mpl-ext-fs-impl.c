/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-mpl-evolution/iris-mpl-ext-fs
*  File Name           : iris-mpl-ext-fs-impl.c
*  Author              :
*  Originated          :
*  Description         : Internal Defines for DAI-MPL-EXT-FS Evo MPL Layer
*
******************************************************************************/

#include "string.h" /*for strlen*/
#include "iris-impl-common.h"
#include "iris-impl-util-log.h"
#include "iris-mpl-ext-fs-impl.h"
#include "iris-mpl-ext-fs.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_EXT_FS_IMPL_logging_id

/*@brief IRIS MPL PS Segment Name for logs*/
#define IRIS_MPL_EXT_FS_SEGMENT_NAME                   "MPL_EXT_FS"

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
/*@brief reference count to avoid multiple Init and Term from Clients*/
static uint32_t f_iris_mpl_ext_fs_init_ref_count = 0U;
IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_EXT_FS_IMPL_logging_id;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Init
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Init (void)
{
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    /*Safe check to confirm IRIS_MPL_EXT_FS is already intialized confirm reference count is zero*/
    if(f_iris_mpl_ext_fs_init_ref_count == 0U)
    {
        fs_status = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(IRIS_MPL_EXT_FS_SEGMENT_NAME,
                                                                    (uint32_t)strlen(IRIS_MPL_EXT_FS_SEGMENT_NAME),
                                                                    &g_IRIS_EXT_FS_IMPL_logging_id);
        IRIS_CHECK_STATUS_AB(fs_status,
                "IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(%s) FAILED, status:0X%X",
                IRIS_MPL_EXT_FS_SEGMENT_NAME, fs_status);

        f_iris_mpl_ext_fs_init_ref_count++;
        IRIS_LOG_MIL((" Initialized ref_count[%d]",f_iris_mpl_ext_fs_init_ref_count));

    }
    else
    {
        /*Increment Init reference count to avoid multiple Init and Term from Clients*/
        f_iris_mpl_ext_fs_init_ref_count++;
        IRIS_LOG_MIL(("Already Initialized, ref_count[%d]..!!",f_iris_mpl_ext_fs_init_ref_count));
    }

EXIT_POINT:

    IRIS_LOG_FN_EXIT(fs_status);
    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Term
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Term (void)
{
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Term");

    /*Decrement Init reference count to avoid multiple Init and Term from Clients*/
    if(f_iris_mpl_ext_fs_init_ref_count != 0U)
    {
        f_iris_mpl_ext_fs_init_ref_count--;
    }

    /*Terminate only if Init reference count is zero*/
    if(f_iris_mpl_ext_fs_init_ref_count == 0U)
    {
        if(IRIS_IMPL_STATUS_OK != IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_EXT_FS_IMPL_logging_id))
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment failed..!!"));
            fs_status = IRIS_IMPL_STATUS_FAILED;
        }
        else
        {
            fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
        }
    }
    else
    {
        IRIS_LOG_MIL(("Term Pending ref_count[%d]",f_iris_mpl_ext_fs_init_ref_count));
    }

    IRIS_LOG_FN_EXIT(fs_status);
    return fs_status;
}

