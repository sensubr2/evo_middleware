/* Std includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>

/* cmcf includes */
#include "diag_log.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"

#include "locator.h"
#include "pvr_log.h"

/* Service includes */
#include "dbengine_api.h"
#include "db_client_api.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_planner.h"

#define MAX_NUM_ENTERIES (5)

static const char *poster_url[MAX_NUM_ENTERIES] = {NULL};
static unsigned long prog_id[MAX_NUM_ENTERIES] = {0};

static bool is_vod_dld_event = false;
static uint32_t  num_of_enteries = 0;

static char media_url[] = {0};

SYSTEM_STATUS DBP_SetContent(uint32_t count, const char** url, uint32_t *progId, bool is_dld_event)
{
    uint32_t idx = 0;

    is_vod_dld_event = is_dld_event;
    num_of_enteries = count;

    if (num_of_enteries)
    {
        for (idx = 0; idx < num_of_enteries; idx++)
        {
            poster_url[idx] = url[idx];
            prog_id[idx] = progId[idx];
        }
    }
    else
    {
        memset(&poster_url[0], 0, MAX_NUM_ENTERIES);
        memset(&prog_id[0], 0, MAX_NUM_ENTERIES);
    }
}

ULONG DBP_FormatContentQueryEx(_in_ DBP_DB_TYPE db_type,
                            _in_ DBP_CONTENT_ELEMENT *where_props,
                            _in_ UBYTE *m_operator,
                            _in_ UBYTE *conjunction,
                            _out_ UBYTE *sql_query)
{
    return (0);
}

UBYTE *DP_DB_GetPropertyName(DBP_DB_TYPE db_type, ULONG prop)
{
    UBYTE *prop_name = NULL;

    if ((db_type == PVRDB_DB_TYPE_PLANNER) && (prop == EMD_PLANNER_PROP_EVENT_MEDIA))
    {
        prop_name = "EvtMed";
    }

    return (prop_name);
}

SYSTEM_STATUS DBP_GetContentCountEx(_in_ DBP_CONTENT_REQUEST_RESULT *req_res)
{
    req_res->result->total_available_results = num_of_enteries;
    return (SYSTEM_STATUS_OK);
}

const char* DBP_GetUpdateContent(void)
{
    return (media_url);
}

SYSTEM_STATUS DBP_UpdateContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents)
{
    memcpy(media_url, update_content_element->content_property->property_value.char_value.char_value,
                 strlen(update_content_element->content_property->property_value.char_value.char_value));
}

SYSTEM_STATUS DBP_GetContent(_in_ DBP_CONTENT_REQUEST *content_request,
                                    _out_ DBP_CONTENT_RESULT *content_result)
{
    int i =0;
    int loop =0;
    uint32_t poster_url_idx = 0;
    uint32_t prog_id_idx = 0;

    unsigned long *j = content_request->content_req_prop.prop_id_list;

    for (i = 0; i < content_request->content_req_prop.num_props; i++)
    {
        if (j[i] == EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT)
        {
            *content_result->content_res_props[i].integer_value = is_vod_dld_event;
        }
        else if (EMD_PLANNER_PROP_EVENT_MEDIA == j[i])
        {
            for (loop = 0; loop < num_of_enteries; loop++)
            {
                if (poster_url[poster_url_idx] != NULL)
                {
                    strncpy_s(content_result->content_res_props[i + (loop * content_request->content_req_prop.num_props)].char_value.char_value, 2048,
                                     poster_url[poster_url_idx], strlen(poster_url[poster_url_idx]) + 1);
                    poster_url_idx++;
                }
            }
        }
        else if (EMD_PLANNER_PROP_PROGRAMID == j[i])
        {
            for (loop = 0; loop < num_of_enteries; loop++)
            {
                *content_result->content_res_props[i + (loop * content_request->content_req_prop.num_props)].integer_value = (unsigned long)prog_id[prog_id_idx];
                prog_id_idx++;
            }
        }
    }
    return DP_API_STATUS_OK;
}

