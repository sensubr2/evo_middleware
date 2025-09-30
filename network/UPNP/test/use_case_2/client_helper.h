/*
 Copyright (c) NDS Limited 2010

 P R O P R I E T A R Y & C O N F I D E N T I A L

 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the licence that you have entered into with NDS Limited.
 Use of this material without an express licence from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
 */


#ifndef CLIENT_HELPER_H_
#define CLIENT_HELPER_H_

#include <stdio.h>
#include "common_utils.h"
#include "pthread.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#ifndef WIN32
#include <unistd.h>
#endif
#include <stdarg.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>

#include "upnp.h"
#include "upnptools.h"

/*********************************************************************************
 * Client Structures
 ********************************************************************************/

/* each device can contain various services, so it needs to get service IDs too */
struct reg_service {
    char ServiceId[NAME_SIZE];
    char ServiceType[NAME_SIZE];
    char *VariableStrVal[MAXVARS];
    char EventURL[NAME_SIZE];
    char ControlURL[NAME_SIZE];
    char SID[NAME_SIZE];
};

/* each link contains an access to various IDs of the device */
struct RegDevice {
    char UDN[250];
    char DescDocURL[250];
    char FriendlyName[250];
    char PresURL[250];
    int  AdvrTimeOut;
    struct reg_service RegService[SERVICE_SERVCOUNT];
};

/* structure of a link (in order to retrieve data from device) */
struct DeviceNode {
    struct RegDevice device;
    struct DeviceNode *next;
};

/* structures containing data related to a particular client */
typedef struct _Client_Info
{
	/* list of registered devices */
	struct DeviceNode *DevicesList;
	/* searched devices */
	char *ReqDevType;
	/* searched services */
	char *ReqServType;
	char **RequiredServiceName;

	/* Mutex for protecting the global device list in a multi-threaded, asynchronous environment.
	   All functions should lock this mutex before reading or writing the device list.*/
	SYSTEMUTIL_THR_Mutex_t DevListMutex;

	UpnpClient_Handle Cli_Hnd;

}Client_Info;


typedef struct _Search_Target{
	int isDevice;
	char * targetService;
	char * targetDevice;
}Search_Target;


/* structures containing data related to a particular client using a search target structure*/
typedef struct _Client_Info2
{
	/* list of registered devices */
	struct DeviceNode *DevicesList;
	/* search targets*/
	struct _Search_Target *Target_List[5];

	/* Mutex for protecting the global device list in a multi-threaded, asynchronous environment.
	   All functions should lock this mutex before reading or writing the device list.*/
	SYSTEMUTIL_THR_Mutex_t DevListMutex;

	UpnpClient_Handle Cli_Hnd;

}Client_Info2;


//TODO : switch to client info 2
typedef struct _Cli_Item
{
    Client_Info2 *Cli_Info;
    char Location[LINE_SIZE];
    int Expires;

}Cli_Item;

#if UPNP_HAVE_CLIENT
uint32_t CtrlPointAddDevice( Client_Info2 *Cli_Info, SYSTEMUTIL_XML_Document_t DescDoc,char *location,int expires );
uint32_t CtrlPointAddDevice2( Client_Info2 *Cli_Info, SYSTEMUTIL_XML_Document_t DescDoc,char *location,int expires);
void CtrlPointDestroyDevicesList( Client_Info2 *Cli_Info );
void CtrlPointDeleteNode(struct DeviceNode * curdevnode );
uint32_t CtrlPointSendAction( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType,  char *actionname, char **param_name, char **param_val, int param_count, SYSTEMUTIL_XML_Document_t *SoapRespNode );
uint32_t CtrlPointSendActionExt( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *actionname, char **param_name, char **param_val, int param_count, SYSTEMUTIL_XML_Document_t *SoapRespNode );
uint32_t CtrlPointSendActionAsync( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType,  char *actionname, char **param_name, char **param_val, int param_count, Upnp_FunPtr Fun);
uint32_t CtrlPointSendActionExtAsync( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *actionname, char **param_name, char **param_val, int param_count, Upnp_FunPtr Fun);
uint32_t CtrlPointGetDevice( int devnum, struct DeviceNode **devnode );
int CtrlPointHandleEvent( Client_Info2 *Cli_Info, Upnp_SID sid, int evntkey, SYSTEMUTIL_XML_Document_t changes );
int CtrlPointDownloadDescDoc(Client_Info2 *Cli_Info, const char *url, SYSTEMUTIL_XML_Document_t *doc);
uint32_t CtrlPointQueryVarStatus( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *actionname, char **varStatus );
uint32_t CtrlPointQueryVarStatusAsync( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *varName, Upnp_FunPtr Fun);
//uint32_t CtrlPointQueryVarStatusAsync( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *varName);
#else
UPNP_INLINE void CtrlPointDestroyDevicesList( Client_Info2 *Cli_Info ){}
UPNP_INLINE static void CtrlPointDeleteNode(struct DeviceNode * curdevnode ){}
UPNP_INLINE uint32_t CtrlPointAddDevice( Client_Info2 *Cli_Info, SYSTEMUTIL_XML_Document_t DescDoc,char *location,int expires ){}
UPNP_INLINE uint32_t CtrlPointAddDevice2( Client_Info2 *Cli_Info, SYSTEMUTIL_XML_Document_t DescDoc,char *location,int expires){}
UPNP_INLINE uint32_t CtrlPointSendAction( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType,  char *actionname, char **param_name, char **param_val, int param_count, SYSTEMUTIL_XML_Document_t *SoapRespNode ){}
UPNP_INLINE uint32_t CtrlPointSendActionExt( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *actionname, char **param_name, char **param_val, int param_count, SYSTEMUTIL_XML_Document_t *SoapRespNode ){}
UPNP_INLINE uint32_t CtrlPointSendActionAsync( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType,  char *actionname, char **param_name, char **param_val, int param_count, Upnp_FunPtr Fun ){}
UPNP_INLINE uint32_t CtrlPointSendActionExtAsync( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *actionname, char **param_name, char **param_val, int param_count, Upnp_FunPtr Fun ){}
UPNP_INLINE static uint32_t CtrlPointGetDevice( int devnum, struct DeviceNode **devnode ){}
UPNP_INLINE int CtrlPointHandleEvent( Client_Info2 *Cli_Info, Upnp_SID sid, int evntkey, SYSTEMUTIL_XML_Document_t changes ){}
UPNP_INLINE int CtrlPointDownloadDescDoc(Client_Info2 *Cli_Info, const char *url, SYSTEMUTIL_XML_Document_t *doc){}
UPNP_INLINE uint32_t CtrlPointQueryVarStatus( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *actionname, char **varStatus ){}
UPNP_INLINE uint32_t CtrlPointQueryVarStatusAsync( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *varName){}
#endif

#endif /* CLIENT_HELPER_H_ */
