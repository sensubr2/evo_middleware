#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"

#include "ceb_api.h"

CEB_API_STATUS CEB_API_AddUserBookmark (_in_ uint8_t *p_content_uri,
                                        _in_ CEB_IN_PARAM *p_in_params,
                                        _in_ uint8_t num_params,
                                        _out_ uint8_t *p_bookmark_id,
                                        _in_out_ uint8_t *p_bookmark_id_len)
{
    memcpy(p_bookmark_id, "bookmark-1", 10);
    *p_bookmark_id_len = 10;

    return CEB_API_STATUS_OK;
}

CEB_API_STATUS CEB_API_RemoveUserBookmark (_in_ uint8_t *p_bookmark_id)
{
    if (strncmp(p_bookmark_id, "bookmark-1", 10) == 0)
        return CEB_API_STATUS_OK;
    else
        return CEB_API_STATUS_ERROR;
}


