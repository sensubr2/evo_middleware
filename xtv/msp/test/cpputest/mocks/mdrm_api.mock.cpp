#include "CppUTestExt/MockSupport.h"
extern "C"
{
#include <stdio.h>
#include <string.h>
#include "system_exception.h"
#include "systemobject.h"
#include "mdrm_api.h"
}

MDRM_API_STATUS MDRM_API_DestroyRequest(MDRM_API_REQUEST_HANDLE request_handle)
{
    return (MDRM_API_STATUS)mock().actualCall("MDRM_API_DestroyRequest")
              .withParameter("request_handle", request_handle)
              .returnUnsignedIntValueOrDefault(0);
}

MDRM_API_STATUS MDRM_API_PerformRequest( MDRM_API_REQUEST_PARAMETERS *request_params,  MDRM_API_USER_TAG user_tag,
                                                 MDRM_API_RESPONSE_CALLBACK response_callback, MDRM_API_REQUEST_HANDLE *request_handle )
{
 
    if ((request_params->request_type == MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST) &&
        strcmp((request_params->request.provisionin_params->params->param.provisioningRequestData), "This is provisioning request data") != 0)
    {
        return (MDRM_API_STATUS_NOT_OK);
    }
    else if ((request_params->request_type == MDRM_API_REQUEST_TYPE_LICENSE_REQUEST) &&
             (strcmp((request_params->request.license_params->params[3].param.licenseChallenge), "This is license request data") != 0) &&
             (strcmp((request_params->request.license_params->params[2].param.authorizationToken), "AAAAQAAAAL0AAABgAAAAGgAAAGEAAAACAAIAAABjAAAACACwJSkAsM3pAAAAcAAAAJMCAQAAAAaMHfoIMScukvOgNyZku4aK9aoBD5MOb44wWIUgP09OS8UET0fUK/XYM4esZTYBS7AyuKOI1ZGLzUAu++GgHFYw9fm4uQltvGR6ruMvY1AdNm+Cby9J3Si63cBVJ560ALbBQ8Z+a1DtJ+shxj/lTWC/Gjj6JMvuuZAKYncTFnUNlQBpvno+z7kyLjKlURk=") != 0) &&
             (request_params->request.license_params->params[1].param.License_content_type != 3) &&
             (strcmp((request_params->request.license_params->params[0].param.content_id), "c859b59c-4618-4571-a592-55859c931f88&") != 0))
    {
        return (MDRM_API_STATUS_NOT_OK);
    }

    return (MDRM_API_STATUS)mock().actualCall("MDRM_API_PerformRequest")
              .withParameter("user_tag", user_tag)
              .withOutputParameter("request_handle", request_handle)
              .returnUnsignedIntValueOrDefault(0);
}
