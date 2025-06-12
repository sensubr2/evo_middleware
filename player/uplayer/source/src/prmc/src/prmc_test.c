#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#include <stdint.h>
#include <string.h>
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemitc_api.h"
#include "http_api_async.h"
#include "prmc_api.h"

static PRMC_API_STATUS Response_Callback(PRMC_API_RESPONSE *client_response);
static PRMC_API_STATUS Response_Callback(PRMC_API_RESPONSE *client_response)
{
    PRMC_API_REQ_RESP_PARAM *param_ptr;
    uint32_t count = 0;
    printf("Client Response_Callback Called\n");
    if(client_response->response.create_session_response != NULL)
    {
        param_ptr = client_response->response.create_session_response->params;
        for(; count < client_response->response.create_session_response->number_of_params; count++, param_ptr++)
        {
            if (param_ptr->param_type == PRMC_API_PARAM_TYPE_S_SESSION_ID)
            {
                printf("%s\n", param_ptr->param.session_id);
            }
            else if (param_ptr->param_type == PRMC_API_PARAM_TYPE_S_PLAYBACK_URL)
            {
                printf("%s\n", param_ptr->param.playback_url);
            }
            else if (param_ptr->param_type == PRMC_API_PARAM_TYPE_S_DRM_TOKEN)
            {
                printf("%s\n", param_ptr->param.drm_token);
            }
            else if (param_ptr->param_type == PRMC_API_PARAM_TYPE_I_KEEP_ALIVE_RATE)
            {
                printf("%d\n", *param_ptr->param.keepalive_rate);
            }
        }
    }
    return(PRMC_API_STATUS_OK);
}


void TEST_PRMC()
{
    PRMC_API_REQUEST_PARAMETERS request_params;
    PRMC_API_REQUEST_HANDLE request_handle;
    bool is_managed_session = 0;
    bool is_drm_free = 1;

    request_params.request_type = PRMC_API_REQUEST_TYPE_CREATE_SESSION;
    request_params.request.create_session_params = (PRMC_API_CREATE_SESSION_PARAMS*)APIMalloc(sizeof(PRMC_API_CREATE_SESSION_PARAMS));

    request_params.request.create_session_params->number_of_params = 8;
    request_params.request.create_session_params->params = APIMalloc(sizeof(PRMC_API_REQ_RESP_PARAM) * 5);

    request_params.request.create_session_params->params[0].param_type = PRMC_API_PARAM_TYPE_S_DEVICE_ID_TYPE;
    request_params.request.create_session_params->params[0].param.device_id  = "DEVICE_ID_UPM";

    request_params.request.create_session_params->params[1].param_type = PRMC_API_PARAM_TYPE_S_DEVICE_ID;
    request_params.request.create_session_params->params[1].param.device_id  = "123456";

    request_params.request.create_session_params->params[2].param_type = PRMC_API_PARAM_TYPE_S_CONTENT_TYPE;
    request_params.request.create_session_params->params[2].param.content_type  = "VOD";

    request_params.request.create_session_params->params[3].param_type = PRMC_API_PARAM_TYPE_S_CONTENT_ID_TYPE;
    request_params.request.create_session_params->params[3].param.content_id_type  = "URL";

    request_params.request.create_session_params->params[4].param_type = PRMC_API_PARAM_TYPE_S_CONTENT_ID;
    request_params.request.create_session_params->params[4].param.content_id  = "http://google.com";

    request_params.request.create_session_params->params[5].param_type = PRMC_API_PARAM_TYPE_B_SESSION_TYPE;
    request_params.request.create_session_params->params[5].param.is_managed_session  = &is_managed_session;

    request_params.request.create_session_params->params[6].param_type = PRMC_API_PARAM_TYPE_B_IS_DRM_FREE;
    request_params.request.create_session_params->params[6].param.is_drm_free  = &is_drm_free;

    request_params.request.create_session_params->params[7].param_type = PRMC_API_PARAM_TYPE_S_CATALOGUE_ID;
    request_params.request.create_session_params->params[7].param.catalogue_id  = "1001";

    PRMC_API_PerformRequest(&request_params, 2, Response_Callback, &request_handle);
    APIFree(request_params.request.create_session_params->params);
    APIFree(request_params.request.create_session_params);
}
#endif
