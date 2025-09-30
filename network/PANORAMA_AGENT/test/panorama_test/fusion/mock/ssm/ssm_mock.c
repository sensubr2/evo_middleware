#include "ssm_api_componentrecord.h"
#include "ssm_api_searchcriteria.h"
#include "ssm_api_search.h"
#include "ssm_api_searchcriteria.h"


static uint8_t myIpcAddress[SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH];

SYSTEM_STATUS SSM_API_Init(){ return SSM_STATUS_OK;}


SYSTEM_STATUS SSM_API_Term(){ return SSM_STATUS_OK;}


SYSTEM_STATUS SSM_API_ComponentRecord_Create(SSM_API_ComponentRecord_Hdl* componentRecordHdl, const uint8_t* name, const IPC_SERVER_Address* ipcAddress)
{
    strncpy(myIpcAddress, ipcAddress->localAddress, SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH);
    return SSM_STATUS_OK;
}


SYSTEM_STATUS SSM_API_SearchCriteria_Create(SSM_API_SearchCriteria_Hdl* searchCriteriaHdl)
{ return SSM_STATUS_OK; }


SYSTEM_STATUS SSM_API_SearchCriteria_SetComponentName(SSM_API_SearchCriteria_Hdl searchCriteriaHdl, const uint8_t* name)
{ return SSM_STATUS_OK; }

static void blabla(void * bla)
{
    SSM_API_Search_ResultsCb * searchResultsCb = bla;
    (*searchResultsCb)(NULL, 1);
}

SYSTEM_STATUS SSM_API_Search_Create(SSM_API_Search_Hdl* searchHdl,
                                    SSM_API_SearchCriteria_Hdl searchCriteriaHdl,
                                    SSM_API_Search_ResultsCb searchResultsCb)
{
    blabla(&searchResultsCb);
    return SSM_STATUS_OK;

}

SYSTEM_STATUS SSM_API_SearchCriteria_Delete(SSM_API_SearchCriteria_Hdl searchCriteriaHdl)
{ return SSM_STATUS_OK; }

SYSTEM_STATUS SSM_API_Search_GetResult(SSM_API_Search_Hdl searchHdl, uint32_t elem, SSM_API_ComponentRecord_Hdl* recordHdl)
{ return SSM_STATUS_OK; }

SYSTEM_STATUS SSM_API_ComponentRecord_GetIpcAddress(SSM_API_ComponentRecord_Hdl componentRecordHdl, uint8_t* ipcAddress)
{
memcpy(ipcAddress, myIpcAddress, SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH);
return SSM_STATUS_OK;
}

SYSTEM_STATUS SSM_API_Search_Delete(SSM_API_Search_Hdl searchHdl)
{ return SSM_STATUS_OK; }

SYSTEM_STATUS SSM_API_ComponentRecord_Update(SSM_API_ComponentRecord_Hdl componentRecordHdl)
{ return SSM_STATUS_OK; }

SYSTEM_STATUS SSM_API_ComponentRecord_Delete(SSM_API_ComponentRecord_Hdl componentRecordHdl)
{ return SSM_STATUS_OK; }
