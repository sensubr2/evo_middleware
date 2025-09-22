#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "llt_vgc_sac4_server.h"
#include "systemconfig_common.h"
#include "port_socket.h"


#define MAX_SERVER_HOST_LEN				32


XDEBUG_DEFINE_FILE(__FILE__, LLT);


XSTATUS LLT_SAC4_Server_ListenerForClients(LLT_SAC4_Server_Object *  pLltSac4Server)  {
	VGC_DRM_STATUS ret;

	XDEBUG_DEFINE_FUNC(LLT_SAC4_Server_ListenerForClients);

	ret = VGC_DRM_Maintenance_SetListenerProperties(VGC_DRM_INVALID_OBJECT_HANDLE,VGC_HOME_NETWORK_URL_TYPE, pLltSac4Server->localServerListeningIP, pLltSac4Server->localServerListeningPort);
	if(VGC_DRM_STATUS_OK != ret) 	{
		LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, ret, "VGC_DRM_Maintenance_SetListenerProperties", 0);
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_0(0u,"LLT_SAC4_Server_PendForResponse : VGC_DRM_Maintenance_SetListenerProperties passed");
	
	return XSTATUS_OK;
}



