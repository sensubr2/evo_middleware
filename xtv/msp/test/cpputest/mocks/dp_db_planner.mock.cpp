#include "CppUTestExt/MockSupport.h"
extern "C"
{
	#include "cmsphelper.hpp"
	#include "dp_db_planner.h"


	SYSTEM_STATUS DBP_RegisterClientHandle(DBC_CLIENT_HANDLE client_handle)
	{
		return DP_API_STATUS_OK;
	}

	SYSTEM_STATUS DBP_GetContentCountEx(_in_out_ DBP_CONTENT_REQUEST_RESULT *req_res)
	{
		return DP_API_STATUS_OK;
	}

	SYSTEM_STATUS DBP_GetContent(DBP_CONTENT_REQUEST *content_request, DBP_CONTENT_RESULT *content_result)
	{
		return DP_API_STATUS_OK;
	}

	SYSTEM_STATUS DBP_MiscAction(DBP_MISC_ACTION action, void *p_data)
	{
        return mock().actualCall("DBP_MiscAction")
                     .withParameter("action", action)
                     .withParameter("p_data", p_data)
                     .returnUnsignedIntValueOrDefault(DP_API_STATUS_OK);
	}

	SYSTEM_STATUS DBP_DeleteContent(ULONG program_id)
	{
		return DP_API_STATUS_OK;
	}

    ULONG DBP_FormatContentQueryEx(DBP_DB_TYPE db_type,
                        DBP_CONTENT_ELEMENT *where_props,
                        UBYTE *m_operator,
                        UBYTE *conjunction,
                        UBYTE *sql_query)
    {

        return 0;
    }

}
