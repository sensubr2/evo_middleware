
#include "CppUTestExt/MockSupport.h"
extern "C"
{
 #include <string.h>
 #include <stdio.h>
 #include "basictypes.h"
 #include "system_common.h"
 #include "pvr_db.h"
 #include "dp_api.h"
 #include "dp_db_util.h"
 #include "x37_ctlg.h"

 static unsigned char mpd_url[128] = "http://d1zonvw5azyrwt.cloudfront.net/vode-dashcisc/e913de4f-67d9-4bfa-b7a3-4d5a85101812/default.mpd";
 static unsigned char download_id[256] = "123456~7891011";

 ULONG DP_DB_GetPropertyID(DBP_DB_TYPE db_type, ULONG xtv_property_id)
 {
   return mock().actualCall("DP_DB_GetPropertyID")
        .withParameter("db_type", db_type)
        .withParameter("xtv_property_id", xtv_property_id)
        .returnUnsignedLongIntValueOrDefault(0);
 }

 int _DP_DB_GetSQLDataType(DBP_DB_TYPE db_type, ULONG indx)
 {
    ULONG schema_size = g_pvr_db_schema_prop_size;
    DP_DB_SCHEMA_PROP *db_schema_prop = NULL;
    UBYTE   sql_datatype = SQL_DATATYPE_NONE;

    if (indx < schema_size)
    {
        db_schema_prop = g_pvr_db_schema_prop;
        sql_datatype = db_schema_prop[indx].sql_datatype;
    }

    return (sql_datatype);
 }

 PVRDB_SQL_DATATYPE DP_DB_GetSQLDataType(DBP_DB_TYPE db_type, ULONG indx)
 {
    mock().actualCall("DP_DB_GetSQLDataType")
          .withParameter("db_type", db_type)
          .withParameter("indx", indx);

    return (PVRDB_SQL_DATATYPE)_DP_DB_GetSQLDataType(db_type, indx);
 }

 SYSTEM_STATUS DP_DB_GetContent(DBP_DB_TYPE db_type, DBP_CONTENT_REQUEST *content_request, DBP_CONTENT_RESULT *content_result)
 {
     if (content_request->content_req_prop.prop_id_list[0] == EMD_PLANNER_PROP_CONTENT_SRC_URL)
     {
         content_result->total_available_results = 1;
         content_result->num_of_results_filled = 1;
         content_result->content_res_props[0].char_value.length = strlen((const char*)mpd_url);
         memcpy(content_result->content_res_props[0].char_value.char_value, mpd_url, strlen((const char*)mpd_url));
     }
     if (content_request->content_req_prop.prop_id_list[0] == EMD_PLANNER_PROP_DOWNLOAD_ID)
     {
         content_result->total_available_results = 1;
         content_result->num_of_results_filled = 1;
         content_result->content_res_props[0].char_value.length = strlen((const char*)mpd_url);
         memcpy(content_result->content_res_props[0].char_value.char_value, download_id, strlen((const char*)download_id));
     }
     return DP_API_STATUS_OK;
 }

 SYSTEM_STATUS DP_DB_UpdateContent(DBP_DB_TYPE db_type, DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_contents)
 {
 	return mock().actualCall("DP_DB_UpdateContent")
        .withParameter("db_type", db_type)
        .withParameterOfType("DBP_CONTENT_ELEMENT", "update_content_element", update_content_element)
        .withParameter("num_of_contents", num_of_contents)
        .returnUnsignedIntValueOrDefault(DP_API_STATUS_OK);
 }
}
