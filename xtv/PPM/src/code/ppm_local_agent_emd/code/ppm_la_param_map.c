/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Mapping Interfaces Implementation
*  File Name           : ppm_la_param_map.c
*  Author              : AkshayR
*  Originated          :
*
*  Description         : Implementation of data mapping from PPM to Local Agent with EMD support
*
******************************************************************************/

#include "type.h"

/* cmcf includes */
#include "diag_log.h"

/* ppm includes */
#include "apippm.h"
#include "ppm_internal.h"

/******************************************************************************
*  Function Name : PPM_LA_GetBookmarkParams
******************************************************************************/
/*!
*  \brief         Get Bookmarks update info from PPM request params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    bookmark_info - Bookmark info for given content.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LA_GetBookmarkParams(
                                PPM_INT_PARAMS                   *int_params,
                                PPM_API_BOOKMARK_OPERATION_INFO  *bookmark_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_UPDATE_REQUEST_PARAMS *update_params = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetBookmarkParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == bookmark_info) ||
        (NULL == (update_params = int_params->req_params.update)))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        memcpy(bookmark_info, update_params->bookmark_info,
            sizeof(PPM_API_BOOKMARK_OPERATION_INFO));

        PPM_LOG_INFO(("bookmark_info = [0x%x], ci = [%s]", bookmark_info,
                      int_params->content_identifier));

        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}
