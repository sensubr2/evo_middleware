/*****************************************************************************
*  Copyright (c) 1997-2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        	 :  HTML_Engine
*  Task/Module Name     :
*  File Name           	 :  jsofflinemsg.h
*  Author              		 :  Vinay M
*
******************************************************************************/


typedef struct _js_offline_msg_header
{
	OFFLINE_MSG_HEADER* offline_message_header;
	ULONG ref_count;
}JS_OFFLINE_MSG_HEADER;


typedef struct _JSOFFLINE_APPMSG_PRIVATE
{
	JS_OFFLINE_MSG_HEADER* js_offline_message_header;
	UBYTE*			  	 payload;
	USHORT 			  	 offline_message_id;
}JSOFFLINE_APPMSG_PRIVATE;

typedef struct _JSOFFHEADER_PRIVATE
{
	JS_OFFLINE_MSG_HEADER* js_offline_message_header;
	USHORT 			  	  offline_message_id;
}JSOFFHEADER_PRIVATE;

extern JSObject *CreateJSOfflineAppMsgObject(JSContext *cx);
extern JSBool JSOfflineAllocatePayload(JSContext *cx,JSObject* obj,ULONG msg_size);
extern JSObject* CreateJSOfflineHeaderObject(JSContext *cx);


