#include "pan_common.h"
#include "pan_params.h"
#include "pan_db.h"

#include "mwds.h"

const char* currentIpParamName = "Device.X_NDS_COM_Obj.LAN.%u.IPAddress";
void evoSetAcsURLCb(PAN_ATTR_CODE_t attrCode, const PAN_ABSTRACT_DATA *pValue);
const struct PAN_DataSource_Tag projDs =
{
    .getParamVal=NULL,
    .setParamVal=NULL,
    .enableValChangeNotification=NULL,
    .disableValChangeNotification=NULL,
        .beginSetSession=NULL,
        .rollbackSetSession=NULL,
        .commitSetSession=NULL,
        .getNextIndex=NULL,
        .addObject=NULL,
        .deleteObject=NULL,
};

SYSTEM_STATUS PROJ_DS_Init(void)
{
    PAN_RegisterDataSource(PAN_GROUP_PROJ, &projDs);

    (void)PAN_SetAttrNotification(PANMW_ATTR_CODE_S_CWMP_ACS__BROADCAST_DEFAULT_URL, evoSetAcsURLCb);
    PAN_CONF_ATTR_RegisterChangeListener(evoSetAcsURLCb);

    return PAN_STATUS_OK;
}
void evoSetAcsURLCb(PAN_ATTR_CODE_t attrCode, const PAN_ABSTRACT_DATA *pValue)
{
    char * url = pValue->ds.string.buf == NULL ? "" : pValue->ds.string.buf;
    if (*url != '\0' )
	{
		mt_cwmp_param_management_server_set_acs_url(url, NULL);
	}
    
}
void PROJ_DS_Term(void)
{
}


