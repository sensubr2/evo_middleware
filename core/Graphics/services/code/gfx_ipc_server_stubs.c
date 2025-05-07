#include "gfx_ipc_server_config.h"


#if !defined __int8_t_defined && !defined __BIT_TYPES_DEFINED__ && !defined __ANDROID__
typedef signed char int8_t;
typedef signed short int16_t;
typedef signed int int32_t;

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
#endif
/********* STUBS HERE ***************/
#ifdef GFX_IPC_SERVER_USE_STUBS

int  WKAPI_dispatchNGBSystemEvent(int a, int b, int c, int d, int e, int f)
{
    return 0;
}

int  IDLAPIRegisterSystemMngtUpgradeCallbacks(int a, int b, int c, int d, int e, int f)
{
    return 0;
}

int  ENGAPISWDownloadGetSwDownloadVersion(int a, int b, int c, int d, int e, int f)
{
    return 0;
}

int  IDLAPIRegisterFrontPanelCallbacks(int a, int b, int c, int d, int e, int f)
{
    return 0;
}



int IDLAPIRegisterCAMgrCallbacks

(int a, int b, int c, int d, int e, int f)
{
    return 0;
}


int APIDavinci_RegisterInterfaceWithMWIPCServer() { return 0; }

#endif 