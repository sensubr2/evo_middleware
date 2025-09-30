/*
	slim_npp_cehtml_ns.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/npglue.h>
#include <slim/app/plginwrap.h>
#include <slim/cehtml/linkbuf.h>
#include <slim/cehtml/utilplugin.h>

#include <slim/app/ce_apppeer.h>	/*(wildcat porting) 20100302*/

#ifdef SDK_CONFIG_USE_NOTIFYSOCKET_PLUGIN

#define ASN_NS_PLUG_IN_DUMMY
#define RETURN_WRITE_READY_NS        65536
#define SLIM_NPP_NS_RECEIVE_BUF_SIZE 1024
#define CHARACTER_EOF                0x04
#define IN_ARGC_NUMBER_ONE           1
#define IN_ARGC_NUMBER_TWO           2
#define IN_ARGC_NUMBER_THREE         3

#define SLIM_NPP_NOTIFY_SOCKET_INFO           SLIM_T("Notify Socket plugin")
#define SLIM_NPP_NOTIFY_SOCKET_DESCRIPTION    SLIM_T("plugin description notify socket")
#define SLIM_NPP_NOTIFY_SOCKET_MIME_MPEG      SLIM_T("application/notifsocket")  /*--- Object type ------ --*/
#define SLIM_NPP_NOTIFY_SOCKET_SUFFIXES       SLIM_T("ns, ns2") /*--- File type ------ --*/
#define SLIM_NPP_NOTIFY_SOCKET_FILEOPEN       SLIM_T("ns plugin file (*.ns)")

struct TNSPData_ {
	NPWindow *fNPWindow;                   /* reserved window handle */
	TPluginStream *fStream;                /* handle to plug-in stream pool */
	slim_int fTCPStatus;                   /* TCP status according to cea specification */
	slim_int fConnectStatus;               /* Connect status */
	TLinkBuffer fReceiveBuffer;				/*buffer for recieved data.*/
#ifdef SLIM_CONFIG_DOM
	TString fOnStatusChangeCallback;
    TString fOnDataArriveCallback;
#endif
};
typedef struct TNSPData_ TNSPData;

/* TCPStatus */
enum{
	SLIM_NPP_NS_TCP_STATUS_CONNECTING = -1,
	SLIM_NPP_NS_TCP_STATUS_NO_CONNECTION = 0,
	SLIM_NPP_NS_TCP_STATUS_CONNECTED,
	SLIM_NPP_NS_TCP_STATUS_SEND_SUCCESS,
	SLIM_NPP_NS_TCP_STATUS_SEND_FAILED
};

/* connection status */
enum {
	SLIM_NPP_NS_DISCONNECT = 0,
	SLIM_NPP_NS_CONNECTING,
	SLIM_NPP_NS_CONNECTED
};

static void
nsPluginTrigger_StatusChange(NPP instance, slim_int infTCPStatus)
{
	TNSPData *p = slim_nil;

	p = instance->pdata;

	if (infTCPStatus != p->fTCPStatus){
		p->fTCPStatus = infTCPStatus;
		if(p->fOnStatusChangeCallback){
			NPN_GetURL(instance, (const char*)TString_Lock(p->fOnStatusChangeCallback), "_self");
			TString_Unlock(p->fOnStatusChangeCallback);
		}
	}
	return;
}

static void
nsPluginTrigger_DataArrive(NPP instance)
{
	TNSPData *p = slim_nil;

	p = instance->pdata;

	if(p->fOnDataArriveCallback){
		NPN_GetURL(instance, (const char*)TString_Lock(p->fOnDataArriveCallback), "_self");
		TString_Unlock(p->fOnDataArriveCallback);
	}
	return;
}

static void
nsPluginReceiver_Reset(NPP instance)
{
	TNSPData *p = instance->pdata;
	SLIM_DP(("nsPluginReceiver_Reset[I]"));
	TLinkBuffer_MakeEmpty(&p->fReceiveBuffer);
	return;
}

static int
nsPluginReceiver_Process(NPP instance)
{
	slim_int result;
	TNSPData *p = instance->pdata;
	slim_byte buf[SLIM_NPP_NS_RECEIVE_BUF_SIZE] = {0};

	if (p->fConnectStatus != SLIM_NPP_NS_CONNECTED) {
		return SLIM_E_GENERIC;
	}

	for (;;) {
		/* --- clear the buf --------*/
		slim_memset(buf, 0, SLIM_NPP_NS_RECEIVE_BUF_SIZE);

		/* --- TPluginStream_Read --------*/
		result = TPluginStream_Read(p->fStream, buf, SLIM_NPP_NS_RECEIVE_BUF_SIZE);

		if (SLIM_E_GENERIC == result) {
			break;
		}

		if (SLIM_E_IOSLEEP == result) {
			break;
		}

		if (result == 0) {
			break;
		}

		if (result > 0) {
			/* --- store retrieved data and trigger data arrive --------*/
			SLIM_DP(("nsPluginReceiver_Process:Copy data from Plug-in stream:%d", result));
			if (TLinkBuffer_Write(&p->fReceiveBuffer, buf, result) < 0) {
				nsPluginReceiver_Reset(instance);
				break;
			}
			continue;
		}
	}

	return result;
}

static slim_bool
TNSPData_Init(TNSPData *pData)
{
	pData->fNPWindow = slim_nil;
	pData->fStream = slim_nil;
	pData->fTCPStatus = SLIM_NPP_NS_TCP_STATUS_NO_CONNECTION;
	pData->fConnectStatus = SLIM_NPP_NS_DISCONNECT;
#ifdef SLIM_CONFIG_DOM
	pData->fOnStatusChangeCallback = slim_nil;
    pData->fOnDataArriveCallback = slim_nil;
#endif /* SLIM_CONFIG_DOM */
	return TLinkBuffer_Initialize(&pData->fReceiveBuffer);
}

static slim_int
TNSPData_SetArguments(TNSPData *pData, int16 argc, char* argn[], char* argv[])
{
	slim_char *s, *tmp;
	slim_int len;

	tmp = slim_nil;
	for(; argc > 0; argn++, argv++, argc--) {
		if (!*argn || !*argv)
			continue;
		s = (slim_char*)*argn;
		len = slim_strlen((slim_char*)*argn);
		if (slim_ss_istreq_ss(s, len, SLIM_T("id"), 2) && len == 2) {
			tmp = (slim_char*)*argv;
			break;
		} else if (!tmp && slim_ss_istreq_ss(s, len, SLIM_T("name"), 4) && len == 4) {
			tmp = (slim_char*)*argv;
		}
	}
	if (tmp) {
		pData->fOnStatusChangeCallback = NFPlugin_MakeCallBackStringWithObjectName(tmp, SLIM_T("onStatusChange"));
		pData->fOnDataArriveCallback = NFPlugin_MakeCallBackStringWithObjectName(tmp, SLIM_T("onDataArrival"));
		if(!pData->fOnStatusChangeCallback || !pData->fOnDataArriveCallback){
			if(pData->fOnStatusChangeCallback) TString_Delete(pData->fOnStatusChangeCallback);
			pData->fOnStatusChangeCallback = slim_nil;
			if(pData->fOnDataArriveCallback) TString_Delete(pData->fOnDataArriveCallback);
			pData->fOnDataArriveCallback = slim_nil;
			return SLIM_E_NOMEM;
		} 
	}
	return SLIM_E_OK;
}

static NPError
nsNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	slim_int ret;
	NPError err = NPERR_NO_ERROR;
	TNSPData *pdata = slim_nil;
	instance->pdata = NPN_MemAlloc(sizeof(TNSPData));
	if (instance->pdata == slim_nil)
		return NPERR_OUT_OF_MEMORY_ERROR;

	pdata = (TNSPData*)instance->pdata;
	if(!TNSPData_Init(pdata))
		return NPERR_OUT_OF_MEMORY_ERROR;

	ret = PluginStream_New(instance, &pdata->fStream);
	if (ret != SLIM_E_OK) {
		if (ret == SLIM_E_NOMEM) {
			err = NPERR_OUT_OF_MEMORY_ERROR;
		} else {
			err = NPERR_GENERIC_ERROR;
		}
		goto error_exit;
	}
#ifdef SLIM_CONFIG_DOM
	if(TNSPData_SetArguments(pdata, argc, argn, argv) != SLIM_E_OK){
		err = NPERR_OUT_OF_MEMORY_ERROR;
		goto error_exit;
	}
#endif
	
	return NPERR_NO_ERROR;

error_exit:
	if (pdata->fStream != slim_nil) {
		TPluginStream_Delete(pdata->fStream);
	}
	NPN_MemFree(instance->pdata);

	return err;
}

static NPError
nsNPP_Destroy(NPP instance, NPSavedData** save)
{
	TNSPData *pData = slim_nil;
	
	pData = instance->pdata;

	TLinkBuffer_Finalize(&pData->fReceiveBuffer);
	
	if (SLIM_NPP_NS_DISCONNECT != pData->fConnectStatus) {
		TPluginStream_Disconnect(pData->fStream);
		pData->fConnectStatus = SLIM_NPP_NS_DISCONNECT;
	}
	TPluginStream_Delete(pData->fStream);
	
#ifdef SLIM_CONFIG_DOM
	if(pData->fOnStatusChangeCallback) TString_Delete(pData->fOnStatusChangeCallback);
    if(pData->fOnDataArriveCallback) TString_Delete(pData->fOnDataArriveCallback);;
#endif

	if (slim_nil != instance->pdata) {
		NPN_MemFree(instance->pdata);
		instance->pdata = slim_nil;
	}

	return NPERR_NO_ERROR;
}

static NPError
nsNPP_SetWindow(NPP instance, NPWindow* window)
{
	TNSPData *pData = slim_nil;
	
	/*--- save the window handle --------*/
	pData = instance->pdata;
	pData->fNPWindow = window;

	return NPERR_NO_ERROR;
}

static NPError
nsNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	return NPERR_NO_ERROR;
}

static NPError
nsNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	return NPERR_NO_ERROR;
}

static int32
nsNPP_WriteReady(NPP instance, NPStream* stream)
{
	return RETURN_WRITE_READY_NS;
}

static int32
nsNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
 	return len;
}

static void
nsNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
	return;
}

static void
nsNPP_HandleConnectEvent(NPP instance, slim_int sub_event)
{
	TNSPData *p = slim_nil;

	p = instance->pdata;

	switch(sub_event) {
	case SLIM_PLUGIN_CONNECTED:
		p->fConnectStatus = SLIM_NPP_NS_CONNECTED;
		nsPluginTrigger_StatusChange(instance, SLIM_NPP_NS_TCP_STATUS_CONNECTED);
		break;
	case SLIM_PLUGIN_DISCONNECTED:
	case SLIM_PLUGIN_CONNECTION_FAILED:
		p->fConnectStatus = SLIM_NPP_NS_DISCONNECT;
		nsPluginTrigger_StatusChange(instance, SLIM_NPP_NS_TCP_STATUS_NO_CONNECTION);
		break;
	default:
		break;
	}

	return;
}

static void
nsNPP_HandleReadEvent(NPP instance, slim_int sub_event)
{
	switch(sub_event) {
	case SLIM_PLUGIN_READ_COMPLETE:
		break;
	case SLIM_PLUGIN_READ_ENABLE:
		nsPluginTrigger_DataArrive(instance);
		break;
	case SLIM_PLUGIN_READ_FAILED:
		nsPluginReceiver_Reset(instance);
		break;
	default:
		break;
	}
	return;
}

static void
nsNPP_HandleWriteEvent(NPP instance, slim_int sub_event)
{
	switch(sub_event) {
	case SLIM_PLUGIN_WRITE_COMPLETE:
		nsPluginTrigger_StatusChange(instance, SLIM_NPP_NS_TCP_STATUS_SEND_SUCCESS);
		break;
	case SLIM_PLUGIN_WRITE_ENABLE:
		break;
	case SLIM_PLUGIN_WRITE_FAILED:
		nsPluginTrigger_StatusChange(instance, SLIM_NPP_NS_TCP_STATUS_SEND_FAILED);
		break;
	default:
		break;
	}
	return;
}

static int16
nsNPP_HandleEvent(NPP instance, void* event)
{
	TAWSEvent *aws_event = slim_nil;

	aws_event = (TAWSEvent*)event;

	switch(aws_event->fKeyCode) {
	case SLIM_PLUGIN_EVENT_CONNECTION:
		nsNPP_HandleConnectEvent(instance, aws_event->fKeyChar);
		break;
	case SLIM_PLUGIN_EVENT_READ:
		nsNPP_HandleReadEvent(instance, aws_event->fKeyChar);
		break;
	case SLIM_PLUGIN_EVENT_WRITE:
		nsNPP_HandleWriteEvent(instance, aws_event->fKeyChar);
		break;
	default:
		break;
	}
	
	return NPERR_NO_ERROR;
}


/*----------------------------------------------*/
/*  nsNDCMethod_openPersistentConnection Method */
/*----------------------------------------------*/
#ifdef SLIM_CONFIG_DOM
static slim_int
nsNDCMethod_openPersistentConnection(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	slim_int port = 0;
	slim_int result = 0;
	slim_bool bSecure = 0;
    TNSPData *pData = instance->pdata;
	slim_char *tmp;
	
	SLIM_DP(("nsNDCMethod_openPersistentConnection"));

	pData->fTCPStatus = SLIM_NPP_NS_TCP_STATUS_CONNECTING;/*Ugh! for trigger onStatusChange*/
	/*--- Check the number of parameters --------*/
	if (IN_ARGC_NUMBER_THREE != in_argc) {
		goto error_exit;
	}

	/*--- Check the status of connection ------ --*/
	if (SLIM_NPP_NS_DISCONNECT != pData->fConnectStatus) {
		goto error_exit;
	}
	
	/*--- Get the parameters ------ --*/
	/*check true "portNr" as port number.*/
	tmp = in_argv[1];
	while (*tmp) {
		if (!slim_isdigit(*tmp)) {
			goto error_exit;
		}
		tmp++;
	}
	port = slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]), slim_nil, slim_nil);
	if (0 > port || port > 65535) {
		goto error_exit;
	}

	/*check true "secure" as Boolean*/
	if (slim_strcmp(in_argv[2], SLIM_T("true")) == 0) {
		bSecure = slim_true;
	} else if (slim_strcmp(in_argv[2], SLIM_T("false")) == 0) {
		bSecure = slim_false;
	} else {
		goto error_exit;
	}

	/*--- establish connection ------ --*/
	/*--- connect ------ --*/
	result = TPluginStream_Connect(pData->fStream, in_argv[0], slim_strlen(in_argv[0]), port, bSecure);
	if (result == SLIM_E_GENERIC) {
		goto error_exit;
	}
	out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
error_exit:
	/*--- wait for the SLIM_PLUGIN_EVENT_CONNECTION event--------*/
	nsPluginTrigger_StatusChange(instance, SLIM_NPP_NS_TCP_STATUS_NO_CONNECTION);
	out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

/*----------------------------------------------*/
/*  nsNDCMethod_getData Method                  */
/*----------------------------------------------*/
static slim_int
nsNDCMethod_getData(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	slim_int result = 0;
	slim_int str_len = 0;
	TNSPData *pData = slim_nil;
	slim_byte tmp[2];

	SLIM_DP(("nsNDCMethod_getData"));

	/*--- Get pData --------*/
	pData = instance->pdata;
	/*--- If connection is disconnected, the method failed --------*/
	if (pData->fConnectStatus != SLIM_NPP_NS_CONNECTED) {
		out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
		out_result->uString.fString = String_NewSS(slim_nil, 0);
		goto function_exit;
	}

	result = nsPluginReceiver_Process(instance);
	if (SLIM_E_NOMEM == result) {
		return result;
	}
	str_len = TLinkBuffer_FindChar(&pData->fReceiveBuffer, CHARACTER_EOF);
	if (str_len == 0) {
		return SLIM_E_WOULDBLOCK;
	}
	out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
	out_result->uString.fString = TLinkBuffer_ReadString(&pData->fReceiveBuffer, str_len - 1);
	TLinkBuffer_Read(&pData->fReceiveBuffer, tmp, 1);
function_exit:
	if(!out_result->uString.fString)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

/*----------------------------------------------*/
/*  nsNDCMethod_sendData Method                 */
/*----------------------------------------------*/
static slim_int
nsNDCMethod_sendData(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	slim_int req_len = 0;
	slim_int result = SLIM_E_GENERIC;
	slim_byte *pt = slim_nil;
	TNSPData *pData = instance->pdata;
	slim_bool bResult = slim_false;

	SLIM_DP(("nsNDCMethod_sendData"));
	nsPluginTrigger_StatusChange(instance, SLIM_NPP_NS_TCP_STATUS_CONNECTED);

	if (IN_ARGC_NUMBER_ONE != in_argc){
		goto function_exit;
	}

	/*--- If connection is disconnected, the method failed --------*/
	if (pData->fConnectStatus != SLIM_NPP_NS_CONNECTED) {
		goto function_exit;
	}

	req_len = slim_strlen(in_argv[0]);

	/*--- Attach new send data --------*/
	pt = slim_memory_zeroalloc(req_len + 1);
	if (slim_nil == pt) {
		return SLIM_E_NOMEM;
	}
	/*--- create the new send data, the end of sendData is EOF --------*/
	slim_memcpy(pt, in_argv[0], req_len);
	pt[req_len] = CHARACTER_EOF;

	/*--- Send process --------*/
	result = TPluginStream_Write(pData->fStream, pt, req_len);
	slim_memory_free(pt);
function_exit:
	if ((0 < result) || (SLIM_E_IOSLEEP == result)) {
		bResult = slim_true;
	}
	out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
	out_result->uBool.fBool = bResult;
	return SLIM_E_OK;
}

static slim_int
nsNDCMethod_close(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNSPData *p = slim_nil;

	p = instance->pdata;
	nsPluginReceiver_Reset(instance);
	TPluginStream_Disconnect(p->fStream);
	p->fConnectStatus = SLIM_NPP_NS_DISCONNECT;
	nsPluginTrigger_StatusChange(instance, SLIM_NPP_NS_TCP_STATUS_NO_CONNECTION);
	out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;	
	return SLIM_E_OK;
}

/*----------------------------------------------*/
/*  tcpStatus Property                      	*/
/*----------------------------------------------*/
static slim_int
nsNDCGetter_tcpStatus(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	TNSPData *pData = slim_nil;

	pData = instance->pdata;

	out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
	out_value->uInt.fInt = (pData->fTCPStatus < SLIM_NPP_NS_TCP_STATUS_NO_CONNECTION)?SLIM_NPP_NS_TCP_STATUS_NO_CONNECTION:pData->fTCPStatus;
	
	return SLIM_E_OK;
}

static slim_int
nsNDCSetter_dummy(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
	return SLIM_E_OK;
}
#endif

/*----------------------------------------------*/
/*  nsNPP_GetValue   		                	*/
/*----------------------------------------------*/
static NPError
nsNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
#ifdef SLIM_CONFIG_DOM
	TNDCObjectInfo object;
	TNDCMethodInfo method[4] = {0};
	TNDCPropInfo prop[1] = {0};
#ifdef STB_PATCHES_216a
    slim_pix ndc;
#endif /* STB_PATCHES_216a */

    if (variable == NPPVpluginNF3DirectConnect) {
		slim_memset(method, 0, sizeof(method));
		method[0].fMethodName = SLIM_T("openPersistentConnection");
		method[0].fMethodProc = nsNDCMethod_openPersistentConnection;
		method[0].fUserData = (slim_opaque)SLIM_T("method openPersistentConnection");
		method[1].fMethodName = SLIM_T("getData");
		method[1].fMethodProc = nsNDCMethod_getData;
		method[1].fUserData = (slim_opaque)SLIM_T("method getData");
		method[2].fMethodName = SLIM_T("sendData");
		method[2].fMethodProc = nsNDCMethod_sendData;
		method[2].fUserData = (slim_opaque)SLIM_T("method sendData");
		method[3].fMethodName = SLIM_T("close");
		method[3].fMethodProc = nsNDCMethod_close;
		method[3].fUserData = (slim_opaque)SLIM_T("method close");

		slim_memset(prop, 0, sizeof(prop));
		prop[0].fPropName = SLIM_T("tcpStatus");
		prop[0].fGetterProc = nsNDCGetter_tcpStatus;
		prop[0].fSetterProc = nsNDCSetter_dummy;
		prop[0].fUserData = (slim_opaque)SLIM_T("prop tcpStatus");
		slim_memset(&object, 0, sizeof(object));
		object.fMethods = SLIM_ARRAYSIZE(method);
		object.fMethodList = method;
		object.fProps = SLIM_ARRAYSIZE(prop);
		object.fPropList = prop;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
#ifdef STB_PATCHES_216a
		err = NPN_RegisterNDCObject(instance, &object,  &ndc, slim_nil);
#else /* STB_PATCHES_216a */
		err = APA_RegisterNDCObject(instance, &object);
#endif /* STB_PATCHES_216a */
    } else
#endif
		err = NPERR_GENERIC_ERROR;

    return err;
}

/*----------------------------------------------*/
/*  Register here               		    	*/
/*----------------------------------------------*/
static slim_bool
TNSPlugin_InitializeNSClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	return slim_true;
}

static void
TNSPlugin_FinalizeNSClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	return;
}

/*----------------------------------------------*/
/*  TNSPlugin_RegisterNSClass    		    	*/
/*----------------------------------------------*/
slim_bool
TNSPlugin_RegisterNSClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	
	/*--- Initialization the Plugin_Class statement ------ --*/
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeNSClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeNSClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 1;      
	plugin_class.fNPPFuncs.newp = nsNPP_New;
	plugin_class.fNPPFuncs.destroy = nsNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = nsNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = nsNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = nsNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = nsNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = nsNPP_WriteReady;
	plugin_class.fNPPFuncs.write = nsNPP_Write;
	plugin_class.fNPPFuncs.event = nsNPP_HandleEvent;
	plugin_class.fNPPFuncs.getvalue = nsNPP_GetValue;

	/*--- Initialization the Plugin_Class Information ------ --*/
	plugin_class.fName = String_NewCS(SLIM_NPP_NOTIFY_SOCKET_INFO);
	plugin_class.fDescription = String_NewCS(SLIM_NPP_NOTIFY_SOCKET_DESCRIPTION);
	plugin_class.fMIMEType = String_NewCS(SLIM_NPP_NOTIFY_SOCKET_MIME_MPEG);
	plugin_class.fSuffixes = String_NewCS(SLIM_NPP_NOTIFY_SOCKET_SUFFIXES);
	plugin_class.fFileOpenName = String_NewCS(SLIM_NPP_NOTIFY_SOCKET_FILEOPEN);

    /*--- Register ------ --*/
	if (slim_nil != plugin_class.fName 
		&& slim_nil != plugin_class.fDescription
		&& slim_nil != plugin_class.fMIMEType
		&& slim_nil != plugin_class.fSuffixes 
		&& slim_nil != plugin_class.fFileOpenName) {
		if (TNSPlugin_RegisterClass(self, &plugin_class))
			return slim_true;
	}
	
	/*--- Free Memory ------ --*/
	if (slim_nil != plugin_class.fName) {
		TString_Delete(plugin_class.fName);
		plugin_class.fName = slim_nil;
	}
	if (slim_nil != plugin_class.fDescription) {
		TString_Delete(plugin_class.fDescription);
		plugin_class.fDescription = slim_nil;
	}
	if (slim_nil != plugin_class.fMIMEType) {
		TString_Delete(plugin_class.fMIMEType);
		plugin_class.fMIMEType = slim_nil;
	}
	if (slim_nil != plugin_class.fSuffixes) {
		TString_Delete(plugin_class.fSuffixes);
		plugin_class.fSuffixes = slim_nil;
	}
	if (slim_nil != plugin_class.fFileOpenName) {
		TString_Delete(plugin_class.fFileOpenName);
		plugin_class.fFileOpenName = slim_nil;
	}
	
	return slim_false;
}

#endif /*SDK_CONFIG_USE_NOTIFYSOCKET_PLUGIN*/

