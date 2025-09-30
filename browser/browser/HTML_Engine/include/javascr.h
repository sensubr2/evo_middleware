/*****************************************************************************
*  Copyright (c) 1997-2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript Interface Header
*  File Name           :  javascr.h
*  Author              :  Steve Taylor
*
*  Description         :  This module handles Javascript scripts and passes them
*                      :  to the Javascript interpreter
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.62  $$Author:   nishanthcv  $$Date:   Feb 01 2007 22:15:22  $
*
******************************************************************************/

#ifndef _JAVASCR_H
#define _JAVASCR_H

/* Javascript security priveleges */
#define SP_UNKNOWN				(0x00000000UL)
#define SP_MODEM_PARAM_CHANGE	(0x00000001UL)

extern BOOLEAN CheckJSSecurityPrivilege(ULONG security_privelege);

extern FRAME *GetCurrentJSFrame(void);

extern STATUS StoreJavaScriptSource(FRAME *frame);
extern void SetJavaScriptVersion(UBYTE *szJavascriptVersion);

extern STATUS LoadJavaScriptSourceFile(FRAME *frame, UBYTE *js_url);
extern STATUS CompileJavaScriptSourceFile(struct content_obj_t *content_obj, JSObject *obj);

extern JSContext *g_JavascriptContext;

/* functions in JAVASCR.C */
extern STATUS InitialiseJavaScript(JSVersion javascriptVersion);
extern void ResetJavaScript(void);
extern void FinishJavaScript(void);
extern STATUS ExecuteJavaScriptSource(FRAME *frame, UBYTE *szFrameSrc, JSObject *obj, const UBYTE *script, jsval *rval);
extern STATUS ExecuteJavaScriptUCSource(FRAME *frame, UBYTE *szFrameSrc, JSObject *obj, const USHORT *script, ULONG length, jsval *rval);

extern JSBool CallJSFunction(FRAME *frame, JSContext *cx, JSObject *obj, JSFunction *fun, uintN argc, 
							 jsval *argv, jsval *rval);
extern JSBool CallJSFunctionValue(FRAME *frame, JSContext *cx, JSObject *obj, jsval fval, uintN argc, 
								  jsval *argv, jsval *rval);
extern BOOLEAN JavaScriptHandleError(FRAME *frame, USHORT errNo, UBYTE *szDescription, UBYTE *szUrl, USHORT lineNo);
extern UBYTE *GetCurrentJSURL(void);

extern JSObject *GetJSNavigatorObject(void);
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
extern JSObject *GetJSBlinkObject(void);
#endif
extern JSObject *GetJSScreenObject(void);
extern JSObject *GetJSHistoryObject(void);
extern JSObject *GetJSAppMgrObject(void);

#ifdef JSMODEM_SUPPORTED
extern JSObject *GetJSModemObject(void);
extern JSObject *CreateJSModemObject(JSContext *cx, JSObject *obj);
#endif /* JSMODEM_SUPPORTED */

#ifdef JSVOD_SUPPORTED
extern JSObject *GetJSVODObject(void);
extern JSObject *CreateJSVODObject(JSContext *cx, JSObject *obj);
extern JSObject *CreateJSVODStreamObject(JSContext *cx, JSObject *obj);
#endif 

extern void DeleteFrameJSObject(FRAME *frame);

/* Browser-defined Javascript objects: */
extern JSObject *CreateJSWindowPrototype(JSContext *cx);
extern JSObject *CreateJSWindowObject(JSContext *cx, FRAME *frame);
extern void AddJSWindowChild(JSContext *cx, FRAME *parentframe, FRAME *childframe);

extern JSObject *CreateJSNavigatorObject(JSContext *cx, JSObject *obj);
extern void JSNavigatorPaletteSet(FRAME *frame);
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
extern JSObject *CreateJSBlinkObject(JSContext *cx, JSObject *obj);
#endif
extern JSObject *CreateJSScreenObject(JSContext *cx, JSObject *obj);

extern JSObject *InitJSLocationClass(JSContext *cx, JSObject *obj);
extern JSObject *CreateJSLocationObject(JSContext *cx, FRAME *frame);

extern JSObject *CreateJSLinkObject(JSContext *cx, FRAME *frame, TAG link);

extern JSObject *InitJSImageClass(JSContext *cx, JSObject *obj);
extern JSObject *CreateJSImageObject(JSContext *cx, FRAME *frame, UBYTE *szName, UBYTE *szSrc);
extern BOOLEAN JSImage_IsDavinciInUse(void);
extern void JSImage_ShutdownDavinci(void);

#ifdef JAVASCRIPT_ALERTBOX_OPTIMIZATION 
extern void JavaScript_AlertBox_Sem_Pend(void);
extern void JavaScript_AlertBox_Sem_Post (void);
#endif /* JAVASCRIPT_ALERTBOX_OPTIMIZATION  */



#ifdef JS_SOUNDCLIP_SUPPORTED
extern JSObject *InitJSSoundClipClass(JSContext *cx, JSObject *obj);
#endif

#ifdef JSDOM_SUPPORTED
extern JSObject *InitJSDOMDocClass(JSContext *cx, JSObject *obj);
extern JSObject *InitJSDOMNodeClass(JSContext *cx, JSObject *obj);
extern JSObject *InitJSDOMNodeListClass(JSContext *cx, JSObject *obj);
extern JSObject *InitJSDOMNamedNodeMapClass(JSContext *cx, JSObject *obj);
#endif /* JSDOM_SUPPORTED */

/* offline comm related */
extern JSObject *InitJSOffheaderClass(JSContext *cx, JSObject *obj);
extern JSObject *InitJSofflineAppMsgClass(JSContext *cx, JSObject *obj);
/* offline comm related */

extern JSObject *InitAppStrtConfigClass(JSContext *cx, JSObject *obj);

/* XML Parser related */
#ifdef FEATURE_XMLDOM_PARSER
extern JSObject *InitJSXMLDOMDocClass(JSContext *cx, JSObject *obj);
extern JSObject *InitJSXMLDOMNodeClass(JSContext *cx, JSObject *obj);
extern JSObject *InitJSXMLDOMNamedNodeMapClass(JSContext *cx, JSObject *obj);
extern JSObject *InitJSXMLDOMNodeListClass(JSContext *cx, JSObject *obj);
#endif


/* XML Parser related */

#ifdef JSIVG_SUPPORTED
extern UBYTE *JsGetIvgVersionString(void);
extern JSObject *InitJSiVGClass(JSContext *cx, JSObject *obj);
extern STATUS JavaScriptHandleIvgCaStatus(ULONG handle);
extern STATUS JavaScriptHandleIvgCaConfigChange(void);

#ifdef JSIVGCS_SUPPORTED
extern JSObject *InitJSiVGCaStatusClass(JSContext *cx, JSObject *obj);
extern void CloseJSiVGCaStatusClass(void);
extern void SignalJsCaStatusQueryResponse(void);
#endif /* JSIVGCS_SUPPORTED */
extern STATUS JavaScriptHandleIvgBmailStatus(void);

#ifdef JSIVGCD_SUPPORTED
extern JSObject *InitJSiVGControlledDataClass(JSContext *cx, JSObject *obj);
#endif
#endif /* JSIVG_SUPPORTED */

extern STATUS JavaScriptHandleCurrentComponentStatus(void *payload);

extern JSObject *InitJSDocumentClass(JSContext *cx, JSObject *obj);
extern JSObject *CreateJSDocumentObject(JSContext *cx, FRAME *frame);

extern JSObject *CreateJSHistoryObject(JSContext *cx, JSObject *proto_obj);

#ifdef ATVEF_TRIGGERS_SUPPORTED
extern JSObject *CreateJSReceiverObject(JSContext *cx, FRAME *frame, UBYTE *szName);
extern FRAME *GetJSReceiverObjFrame(void);
extern BOOLEAN IsJSReceiverEnabled(void);
extern BOOLEAN IsJSReceiverReleasable(void);
#endif /* ATVEF_TRIGGERS_SUPPORTED */

/* Shared property/method handlers: */
extern JSBool win_doc_setLocation(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
extern JSBool captureEvents(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
extern JSBool routeEvent(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
extern JSBool releaseEvents(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
extern JSBool goback(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

/* Triggers a JS fingerprint show/hide notification */
extern void JavaScriptHandleFingerprintNotify(BOOLEAN bShow);

/* TCP Socket Support */
#ifdef FEATURE_IP_SUPPORT
extern JSObject *InitJSSocketClass(JSContext *cx, JSObject *obj);

/* Asynchronous TCP Socket Support */
extern JSObject *InitJSNBSocketClass(JSContext *cx, JSObject *obj);
#endif /* FEATURE_IP_SUPPORT */ 

#ifdef FEATURE_OVERLAY_APP
extern STATUS JavaScriptHandleOverlayApplStateChange(ULONG state);
#endif /* FEATURE_OVERLAY_APP */

#endif /* _JAVASCR_H */


