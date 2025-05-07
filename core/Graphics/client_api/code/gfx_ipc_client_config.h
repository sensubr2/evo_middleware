/** 
(c) CISCO VIDEO TECHNOLOGY PVT LTD
**/

#ifndef __GFX_IPC_CLIENT_CONFIG_H__
#define __GFX_IPC_CLIENT_CONFIG_H__

#define CLIENT_SIGNATURE_MAGIC_WEBKIT "s(Wp=M<fdsPe6*&sdf"


#ifndef GRAPHICS_INTERFACE_NAME
#define GRAPHICS_INTERFACE_NAME "DV3"
#endif

#ifndef GRAPHICS_CLIENT_VERSION_RANGE_START
#define GRAPHICS_CLIENT_VERSION_RANGE_START (2000000) /* This must be defined differently from different clients - a gap of 1 million is recommended between clients */
#endif

#ifndef MW_PROCESS_NAME
#define MW_PROCESS_NAME                 "MW"
#endif


#ifndef GRAPHICS_CLIENT_PROCESS_NAME
#define GRAPHICS_CLIENT_PROCESS_NAME    "BROWSER"
#endif

#ifndef THIS_PROCESS_NAME
#define THIS_PROCESS_NAME GRAPHICS_CLIENT_PROCESS_NAME /* TODO: Remove this and get it from configuration */
#endif


#ifdef  GRAPHICS_CLIENT_COUNT_MAX
#define GFX_CLIENTS_MAX GRAPHICS_CLIENT_COUNT_MAX
#else
#define GFX_CLIENTS_MAX  (1)
#endif

/* DEBUG LOG CONTROL */
#ifdef GFX_CLIENT_DEBUG
#define CLIENT_DBG(x) printf("%s#%d", __FILE__, __LINE__); printf x; printf("\n");
#else
#define CLIENT_DBG(x) 
#endif

#endif

