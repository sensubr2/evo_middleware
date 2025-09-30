/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Global Search Engine
*  Task/Module Name    : GSE PLuginMgr
*  File Name           :
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/

#include <string.h>


#include "systemutil_thread.h"
#include "diag_log.h"


#include "gsa_types.h"          /*To remove dependancy*/
#include "gsa.h"
#include "gsa_api.h"
#include "gsa_mem_port.h"
#include "gsa_os_port.h"
#include "gsa_int.h"
#include "gsa_sessmgr.h"
#include "gsa_parammgr.h"
#include "gsa_list.h"
#include "gsa_listmgr.h"

#include "gsa_plugin.h"

#include "gsa_pluginmgr.h"
#include "gsa_pluginmgr_util.h"
#include "gsa_util.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/


/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_ConvertPluginStatusToGSAStatus
*  Description   : Function converts the status given by the plugin into relevant GSA status.
*
*  Parameters    : plugin_status
*  Returns       : GSA status
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_INT_ConvertPluginStatusToGSAStatus(GSA_PLUGIN_STATUS plugin_status)
{
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_NOT_OK;

    switch (plugin_status)
    {
        case GSA_PLUGIN_STATUS_OK :

            gsa_status = GSA_STATUS_OK;
            break;

        case GSA_PLUGIN_STATUS_INTERNAL_ERROR :
        case GSA_PLUGIN_STATUS_NOT_OK :
        case GSA_PLUGIN_STATUS_NOT_READY :

            gsa_status = GSA_STATUS_NOT_OK;
            break;

        case GSA_PLUGIN_STATUS_INVALID_PARAM :

            gsa_status = GSA_STATUS_INVALID_PARAM;
            break;

        case GSA_PLUGIN_STATUS_OUT_OF_RESOURCE :

            gsa_status = GSA_STATUS_OUT_OF_RESOURCE;
            break;

        case GSA_PLUGIN_STATUS_OUT_OF_MEMORY :

            gsa_status = GSA_STATUS_OUT_OF_MEMORY;
            break;

        default :

            gsa_status = GSA_STATUS_NOT_OK;
            break;

    }

    return gsa_status;
}


