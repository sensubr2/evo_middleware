#include <string.h>

#include "pan_xmlrpc_common.h"
#include "panorama_agent_api.h"
#include "panorama_agent.h"

const char* g_serialNumber=NULL;
const char* g_manufacturerOUI=NULL;


#ifndef FUSION_PANORAMA_SUPPORTED    
#include "sysinit_api.h"
SYSINIT_STATUS SYSINIT_API_NotifyRunLevelChanged( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_RunLevelNotification newRunLevel)
{
	return (SYSINIT_STATUS)0;
}
#endif

int main(int argc, char *argv[])
{
	char tmp[1024];
    if (argc < 2) {
        printf("usage: %s <port>\n", argv[0]);
        return 1;
    }

    if (argc == 4){
	g_serialNumber = argv[2];
	g_manufacturerOUI = argv[3];
	printf("serialNumber=%s manufacturerOUI=%s\n", g_serialNumber, g_manufacturerOUI);
    }

#ifdef FUSION_PANORAMA_SUPPORTED    
    PAN_XMLRPC_COMMON_StartAbyssServer(atoi(argv[1]));
#else
    PAN_API_Init();

    PAN_API_Term();

    PAN_API_ReportEpgVersion("");

    PAN_API_ReportFailure(PAN_API_FailureType_UNDEF, NULL);

	PANORAMA_AGENT_GetVersionString(tmp);

	PANORAMA_AGENT_RunLevelRequest((SYSINIT_RunLevelRequest)1, (SYSINIT_ComponentHandle)1);

#endif

    printf("EXITING!!!\n");     
    return 0;
}


