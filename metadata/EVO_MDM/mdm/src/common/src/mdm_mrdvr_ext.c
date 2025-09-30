/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"
#include "dbengine_api.h"

/* MDM API Includes */
#include "apitype.h"
#include "apiofs.h"
#include "apimdm.h"

/* MDM External Includes */
#include "parambagtypes.h"
#include "parambagapi.h"
#include "content_util.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_rmd_client_internal.h"
#include "mdm_utils.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*****************************************************************************
 *  Function Name : MDM_RMD_FreeMRDVRInfoSlot
 *****************************************************************************/
 /*!
 *  \brief          Reset the MRDVR Info Slot
 *
 *  \param[in]       mrdvr_req_info   -  mrdvr_req_info
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_FreeMRDVRInfoSlot(
                        MRDVR_REQUEST_INFO *  mrdvr_req_info)
{
    MDM_INT_STATUS     mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_RMD_FreeMRDVRInfoSlot");
    MDM_LOG_FN_ENTRY();

    /*
     * Free MRDVR Request Info Structure
     */
    if(NULL != mrdvr_req_info)
    {
        if (PARAMBAG_INVALID_HANDLE != mrdvr_req_info->param_bag_handle)
        {
            (void)PARAMBAG_API_ParameterBagDestroy(mrdvr_req_info->param_bag_handle);
        }

        MDM_CTRL_FreeMemory((void *)mrdvr_req_info);
        mrdvr_req_info = NULL;

    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

