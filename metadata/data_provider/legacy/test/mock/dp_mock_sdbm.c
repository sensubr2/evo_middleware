#include "type.h"
#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apisienq.h"
#include "apisvm.h"

#include "sdbm_util.h"
#include "sdbm.h"

STATUS SDBM_API_GetEPGServiceInfoByIndex (SDBM_CLIENT_HANDLE handle,
    EPG_SERVICE_INFO *serv_info, USHORT index, SDBM_DB_TYPE db_type)
{
	return OK;
}

STATUS SDBM_API_GetDvbServiceInfoByIndex(DVB_SERVICE_INFO *serv_info,
        USHORT srv_index, SDBM_DB_TYPE db_type)
{
	return OK;
}

STATUS SDBM_API_GetDVBServiceExtendedInfoByLocator (SDBM_CLIENT_HANDLE handle,
    EXTENDED_DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc, SDBM_DB_TYPE db_type)
{
	return OK;
}

UBYTE SDBM_API_GetServiceStatusByIndex (USHORT serv_index, SDBM_DB_TYPE type)
{
	return OK;
}

STATUS SDBM_API_IsServiceRefIsInDb(SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc,
    BOOLEAN *ch_found, USHORT *srv_index, SDBM_DB_TYPE db_type)
{
	return OK;
}

STATUS SDBM_API_RegisterClient (SDBM_CLIENT_PARAMS *client_params,
        SDBM_CLIENT_HANDLE *handle)
{
	*handle = -1;
	return OK;
}

STATUS SDBM_API_GetNumOfServices (SDBM_CLIENT_HANDLE handle,
    USHORT *num_of_services, SDBM_DB_TYPE db_type)
{
	return OK;
}

STATUS SDBM_API_DeRegisterClient (SDBM_CLIENT_HANDLE handle)
{
	return OK;
}

STATUS SDBM_API_CreateFilteredList (SDBM_CLIENT_HANDLE handle,
        SDBM_FILTERED_LIST *filtered_list, EPG_SERVICE_LIST_FILTER *filter,
        LIST_SORT_CRITERIA *sort_criteria, SDBM_DB_TYPE db_type)
{
	return OK;
}

ULONG SDBMHELPERS_ServTypeMaskFromServType (SERVICE_TYPE service_type)
{
	return SERV_TYPE_MASK_UNKNOWN;
}

STATUS SDBM_API_GetLocatorByIndex(SDBM_CLIENT_HANDLE handle, LOCATOR *service_locator, USHORT index, SDBM_DB_TYPE db_type)
{
	return OK;
}

STATUS SDBMBATDB_GetDvbServiceInfoByIndex (DVB_SERVICE_INFO *serv_info, USHORT srv_index)
{
    return OK;
}
