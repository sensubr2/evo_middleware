/*
	slim_dom_ext_framework.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOM_EXT_FRAMEWORK_H
#define SLIM_DOM_EXT_FRAMEWORK_H

#include <slim/www/npglue.h>
#include <slim/hbbtv/oipfpeer.h>
#include "slim_dom_ext_util.h"

#define SLIM_DOMEXT_CLASS_TYPE_FLAG_VISUAL 0x00000001
/* i.e. receives UI events, is visible, has window */
#define SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME 0x00000002
/* i.e. has MIME Type, needs HTMLObjectElement interface*/
#define SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION 0x00000004
/* i.e. is a collection, like ChannelList, ProgrammeCollection etc. - which implements item() and [] notation syntax */

/* combination of both above is a standard plug-in and will be standard NDC
valid combinations: 0,1,2 */
#define SLIM_DOMEXT_MAX_MIMETYPES_PER_PLUGIN (10)


/* per class */
/* Data structure that will be exchanged in the peer methods */

/* Data structure that will be kept by the browser internally */

/* Data structure that will be kept associated with the DOMObj, concatenation of the above two */

/* Methods */
/* - Name */
/* - Function pointer */

/* Properties */

/* Peer methods declarations - these should be actually grouped in one file to generate doxy */

/* Callbacks */

enum {
	SLIM_DOMEXT_ATTR_FLAG_NONE = 0x00000000,
	SLIM_DOMEXT_ATTR_FLAG_READONLY = 0x00000001,
	SLIM_DOMEXT_ATTR_FLAG_CONSTANT = 0x00000002,
	SLIM_DOMEXT_ATTR_FLAG_DELAY = 0x00000004
};

struct TDOMExtAttribute_ {
	slim_int	fTokenID;
	slim_char	*fName;
	slim_int	fLen;
	slim_int	fFlag;
	slim_int	fType; /* e.g. JS_PRM_INT */
	slim_opaque	fConstOrDelay;/* valid only for fFlag SLIM_DOMEXT_ATTR_FLAG_CONSTANT */
};
typedef struct TDOMExtAttribute_ TDOMExtAttribute;

struct TDOMExtMethod_ {
	slim_wchar	*fName;
	slim_int	fLen;
	js_ccode	fCCodeProc;
	slim_int	fArgc; 
};
typedef struct TDOMExtMethod_ TDOMExtMethod;

typedef enum TDOMObjCreationReason_
{
	SLIM_DOMEXT_CREATIONREASON_NEW, /* ONLY USED FOR CREATOR = OK ! JavaScript object is created by using new Xxx() */
	SLIM_DOMEXT_CREATIONREASON_JSBIND, /* ONLY USED FOR CREATOR = OK ! JavaScript object is created for a plug-in */
	SLIM_DOMEXT_CREATIONREASON_JSAPPEND, /* ONLY USED FOR CREATOR = OK ! JavaScript object corresponds to a plug-in and is appended, i.e. the JS object is first, plug-in comes later */
	SLIM_DOMEXT_CREATIONREASON_ATTR_CHANNELCONFIG_CHANNELLIST,
	SLIM_DOMEXT_CREATIONREASON_ATTR_DOWNLOADMANAGER_DISCINFO,
	SLIM_DOMEXT_CREATIONREASON_ATTR_OIPFCONFIGURATION_CONFIGURATION,
	SLIM_DOMEXT_CREATIONREASON_ATTR_PARENTALCONTROLMANAGER_PARENTALRATINGSCHEMES,
	SLIM_DOMEXT_CREATIONREASON_ATTR_VIDEOBROADCAST_PROGRAMMES,
	SLIM_DOMEXT_CREATIONREASON_ATTR_DOWNLOAD_PARENTALRATINGS,
	SLIM_DOMEXT_CREATIONREASON_ATTR_PARENTALRATINGSCHEME_THRESHOLD,
	SLIM_DOMEXT_CREATIONREASON_ATTR_PROGRAMME_PARENTALRATING,
	SLIM_DOMEXT_CREATIONREASON_ATTR_DOWNLOAD_DRMCONTROL,
	SLIM_DOMEXT_CREATIONREASON_ATTR_VIDEOBROADCAST_CURRENTCHANNEL,
	SLIM_DOMEXT_CREATIONREASON_ATTR_APPLICATIONPRIVATEDATA_CURRENTCHANNEL,
	SLIM_DOMEXT_CREATIONREASON_ATTR_APPLICATION_APPLICATIONPRIVATEDATA,
	SLIM_DOMEXT_CREATIONREASON_ATTR_APPLICATIONPRIVATEDATA_KEYSET,
	SLIM_DOMEXT_CREATIONREASON_METHOD_CHANNELLIST_GETCHANNEL,
	SLIM_DOMEXT_CREATIONREASON_METHOD_CHANNELLIST_GETCHANNELBYTRIPLET,
	SLIM_DOMEXT_CREATIONREASON_METHOD_DOWNLOADMANAGER_GETDOWNLOADS,
	SLIM_DOMEXT_CREATIONREASON_METHOD_DOWNLOADMANAGER_CREATEFILTEREDLIST,
	SLIM_DOMEXT_CREATIONREASON_METHOD_APPLICATIONMANAGER_GETOWNERAPPLICATION,
	SLIM_DOMEXT_CREATIONREASON_METHOD_VIDEOBROADCAST_CREATECHANNELOBJECT,
	SLIM_DOMEXT_CREATIONREASON_METHOD_VIDEOBROADCAST_GETCOMPONENTS,
	SLIM_DOMEXT_CREATIONREASON_METHOD_AVCONTROL_GETCOMPONENTS,
	SLIM_DOMEXT_CREATIONREASON_METHOD_PARENTALRATINGSCHEMECOLLECTION_GETPARENTALRATINGSCHEME,
	SLIM_DOMEXT_CREATIONREASON_METHOD_VIDEOBROADCAST_GETCHANNELCONFIG,
	SLIM_DOMEXT_CREATIONREASON_METHOD_APPLICATION_CREATEAPPLICATION,
	SLIM_DOMEXT_CREATIONREASON_INDEXED_CHANNELLIST_CHANNEL,
	SLIM_DOMEXT_CREATIONREASON_INDEXED_DOWNLOADCOLLECTION_DOWNLOAD,
	SLIM_DOMEXT_CREATIONREASON_INDEXED_DRMCONTROLINFOCOLLECTION_DRMCONTROLINFORMATION,
	SLIM_DOMEXT_CREATIONREASON_INDEXED_PARENTALRATINGCOLLECTION_PARENTALRATING,
	SLIM_DOMEXT_CREATIONREASON_INDEXED_PARENTALRATINGSCHEMECOLLECTION_PARENTALRATINGSCHEME,
	SLIM_DOMEXT_CREATIONREASON_INDEXED_PROGRAMMECOLLECTION_PROGRAMME,
	SLIM_DOMEXT_CREATIONREASON_INDEXED_AVCONTROL_AVCOMPONENTARRAY_GETCOMPONENT,
	SLIM_DOMEXT_CREATIONREASON_INDEXED_VIDEOBROADCAST_AVCOMPONENTARRAY_GETCOMPONENT,
	SLIM_DOMEXT_CREATIONREASON_NEW_CONFIGURATION,
	SLIM_DOMEXT_CREATIONREASON_NEW_DISCINFO,
	SLIM_DOMEXT_CREATIONREASON_NEW_APPLICATIONPRIVATEDATA,
	SLIM_DOMEXT_CREATIONREASON_NEW_AVCOMPONENTARRAY,
	SLIM_DOMEXT_CREATIONREASON_NEW_DOWNLOAD,
	SLIM_DOMEXT_CREATIONREASON_NEW_DOWNLOADCOLLECTION,
	SLIM_DOMEXT_CREATIONREASON_NEW_DRMCONTROLINFOCOLLECTION,
	SLIM_DOMEXT_CREATIONREASON_NEW_DRMCONTROLINFORMATION,
	SLIM_DOMEXT_CREATIONREASON_NEW_PARENTALRATING,
	SLIM_DOMEXT_CREATIONREASON_NEW_PARENTALRATINGCOLLECTION,
	SLIM_DOMEXT_CREATIONREASON_NEW_PARENTALRATINGSCHEME,
	SLIM_DOMEXT_CREATIONREASON_NEW_PARENTALRATINGSCHEMECOLLECTION,
	SLIM_DOMEXT_CREATIONREASON_NEW_PROGRAMME,
	SLIM_DOMEXT_CREATIONREASON_NEW_PROGRAMMECOLLECTION,
	SLIM_DOMEXT_CREATIONREASON_NEW_KEYSET,
	SLIM_DOMEXT_CREATIONREASON_NEW_OIPFOBJECTFACTORY,
	SLIM_DOMEXT_CREATIONREASON_NEW_OIPFCONFIGURATION,
	SLIM_DOMEXT_CREATIONREASON_EVENT_APPLICATION,
	SLIM_DOMEXT_CREATIONREASON_EVENT_DOWNLOADMANAGER_ONDOWNLOADSTATECHANGE,
	SLIM_DOMEXT_CREATIONREASON_EVENT_VIDEOBROADCAST_ONPARENTALRATINGCHANGE,
	SLIM_DOMEXT_CREATIONREASON_EVENT_CHANNELCHANGESUCCEEDED,
	SLIM_DOMEXT_CREATIONREASON_EVENT_CHANNELCHANGEERROR,
	SLIM_DOMEXT_CREATIONREASON_EXTERNAL_DRMCONTROLINFORMATION
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	,
	SLIM_DOMEXT_CREATIONREASON_METHOD_SEARCHMANAGER_CREATESEARCH,
	SLIM_DOMEXT_CREATIONREASON_METHOD_METADATASEARCH_CREATEQUERY,
	SLIM_DOMEXT_CREATIONREASON_ATTR_METADATASEARCH_QUERY,
	SLIM_DOMEXT_CREATIONREASON_ATTR_METADATASEARCH_RESULT,
	SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_AND,
	SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_OR,
	SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_NOT,
	SLIM_DOMEXT_CREATIONREASON_METHOD_SEARCHRESULTS_ITEM,
	SLIM_DOMEXT_CREATIONREASON_METHOD_SEARCHMANAGER_GETCHANNELCONFIG,
	SLIM_DOMEXT_CREATIONREASON_ATTR_METADATAUPDATEEVENT_OBJECT_CHANNEL,
	SLIM_DOMEXT_CREATIONREASON_ATTR_METADATAUPDATEEVENT_OBJECT_PROGRAMME
#endif
	,
	SLIM_DOMEXT_CREATIONREASON_TABLE_LENGTH
#ifndef STB_PATCHES_ST20
,
#endif
} TDOMObjCreationReason;

typedef struct TDOMExtValuePassFilteredList_
{
	OIPFDownloadDomainEnum fCurrentDomain;
	slim_int fStates;
} TDOMExtValuePassFilteredList;

typedef void (*TDOMExtClassInitializer)(TDOMObjClass *in_class);

typedef slim_bool (*TDOMExtClassAttributeGet)(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
typedef slim_bool (*TDOMExtClassAttributeSet)(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v);
typedef slim_bool (*TDOMExt_RegisterPlugin)(TNSPlugin *self);
typedef void (*TDOMExtObjCreator)(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason);
typedef slim_bool (*TDOMExtObjArrayNotation)(TScriptEngine self, TDOMObj in_obj, slim_int in_index,TDOMValue *out_v);
typedef slim_bool (*TDOMExtNewProtoInstanceForIndex)(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);

typedef struct TDOMExtMimeTypeList_ {
	slim_char *fMIMEName[SLIM_DOMEXT_MAX_MIMETYPES_PER_PLUGIN];
	slim_char *fMIMEDescription[SLIM_DOMEXT_MAX_MIMETYPES_PER_PLUGIN];
	slim_char *fMIMETypes[SLIM_DOMEXT_MAX_MIMETYPES_PER_PLUGIN];
	slim_char *fMIMEExtensions[SLIM_DOMEXT_MAX_MIMETYPES_PER_PLUGIN];
	slim_char *fMIMEFileOpen[SLIM_DOMEXT_MAX_MIMETYPES_PER_PLUGIN];
	slim_int fNumMimeTypes;
} TDOMExtMimeTypeList;

/* Compatibility */
#ifdef SLIM_CONFIG_LOOM
typedef slim_bool (*js_method_construct)(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_reg);
enum {
	JS_PRM_NAN = 0,
	JS_PRM_POSITIVEINFINITY = 1,	/* don't change */
	JS_PRM_NEGATIVEINFINITY = 2,	/* don't change */
	JS_PRM_DOUBLE,
	JS_PRM_INT,
	JS_PRM_MINUSZERO,
	JS_PRM_UNDEFINED,
	JS_PRM_NULL,
	JS_PRM_BOOL,
	JS_PRM_STRING,
	JS_PRM_GETTERSETTER,	/* for getter, setter. internal value type */
	JS_PRM_OBJECT,
	JS_PRM_DID,				/* An code type, IDentifier after '.' */
	JS_PRM_DELAYOBJECT,		/* An internal type */
	JS_PRM_CCODE,
	JS_PRM_FUNCTION,		/* An internal type */
	JS_PRM_ID,				/* A token type */
	JS_PRM_LID,				/* A token type, Left-Hand-Side Expression */
	JS_PRM_RESERVED,		/* obsolete */
	JS_PRM_AUTOSEMICOLON,	/* obsolete */
	JS_PRM_LINETERM,		/* A token type */
	JS_PRMS
};
#define JS_PRM_COREDATA (1022)
enum {
	JS_PRM_REGEXP = JS_PRM_COREDATA,
	JS_PRM_TIME
};
/* Compatibility end */
#endif /*SLIM_CONFIG_LOOM*/

struct TDOMExtClassEntry_ {
	slim_int					fInterfaceID;
	slim_int					fClassID; /* SLIM_OBJCLASS_DOM_OBJECT .. SLIM_OBJCLASS_DOM_enums */
	slim_char					*fClassName;
	slim_int					fClassNameLen;
	slim_int					fClassType; /* SLIM_DOMEXT_CLASS_TYPE_FLAG_XXX */
	TDOMExtMimeTypeList			fMIMETypeList;
	TDOMExt_RegisterPlugin		fPluginRegistrar;
	TDOMExtClassInitializer		fInitializer;
	const TDOMExtMethod			*fMethods;
	slim_int					fMethodsCount;
	const TDOMExtAttribute		*fAttributes;
	slim_int					fAttributesCount;
	TDOMExtClassAttributeGet	fAttributeGetter;
	TDOMExtClassAttributeSet	fAttributeSetter;
	js_method_construct			fConstructor;
	js_method_finalize			fDestructor;
	TDOMExtObjCreator			fCreator;
	TDOMExtObjArrayNotation     fArrayNotation;
	TDOMExtNewProtoInstanceForIndex fProtoInstanceForIndex;
};
typedef struct TDOMExtClassEntry_ TDOMExtClassEntry;

void
TDOMExt_RegisterInstance(TOIPFInstanceID* inout_instance, slim_opaque in_obj, OipfInstanceType in_type);
void
TDOMExt_UnregisterInstance(TOIPFInstanceID* inout_instance);
void
TDOMExt_DiscardRemainingInstanceIDs();

slim_int
TDOMExt_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID);

slim_int
TDOMObj_GetPluginInstance(TScriptEngine in_engine, TDOMObj self, TNSPlugin **out_plugin, slim_pix *out_pix);
slim_int
TDOMExt_GetPluginDataFromDomObj(TScriptEngine in_engine, TDOMObj in_obj, slim_opaque *out_pdata);
slim_int
TDOMExt_SetPluginDataForDomObj(TScriptEngine in_engine, TDOMObj in_obj, slim_opaque in_pdata);


TDOMObj
DOMExt_NewInstance(TScriptEngine in_engine, slim_int in_classSeqID, TDOMObj in_func, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason);
TDOMObj
DOMExt_NewProtoInstance(TScriptEngine self, slim_int in_classSeqID, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, TString in_ctor_param, TDOMObjCreationReason in_reason);
TDOMObj
DOMExt_NewMIMEObj(TScriptEngine in_engine, slim_int in_ifType, TDOMObj in_parent);
slim_int
TDOMExt_PluginObj_Get(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *out_v);
slim_int
TDOMExt_PluginObj_CanPut(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMCanPutInfo *out_canput);
slim_bool
TDOMExt_PluginObj_Put(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *in_v, slim_int in_attr);
slim_int
TDOMBind_CallHandler(TBrowserPane *self, TDOMObj in_obj, slim_char* in_handlername);
slim_bool
TDOMExt_IsMIMETypeMatch(slim_char *in_ss, slim_int in_sslen, const TDOMExtClassEntry* in_domExtClass);

typedef struct iTDOMExt_ObjectHolder_
{
	TSpecList fObjects; /* list of TDOMExt_PluginJSEntry's */

} iTDOMExt_ObjectHolder;

typedef slim_handle TDOMExt_ObjectHolder;

TDOMExt_ObjectHolder TDOMExtObjectHolder_Initialize(TDOMExt_ObjectHolder* in_holder);
void TDOMExtObjectHolder_Finalize(TDOMExt_ObjectHolder* inout_holder);
TDOMExt_ObjectHolder TDOMExt_GetObjectHolderByPane(TBrowserPane* in_pane);
TDOMExt_ObjectHolder TDOMExt_GetObjectHolderByScriptEngineClass(TScriptEngineClass *in_engine_class);
/* if returns == 0, registration and OIPFInstance registration need to be performed */
slim_handle TDOMExtObjectHolder_FindObjectValue(TDOMExt_ObjectHolder self, slim_pix in_outline_pix, TPageOutline *outline, slim_pix* out_pix);
slim_int TDOMExtObjectHolder_RegisterObjectValueByDomObj(TDOMExt_ObjectHolder self, slim_pix in_objpix, slim_pix in_outline_pix, TPageOutline *outline, TDOMObj in_obj, slim_handle in_objectvalue);
slim_int TDOMExtObjectHolder_RegisterObjectValueByNPP(TDOMExt_ObjectHolder self, slim_pix in_objpix, slim_pix in_outline_pix, TPageOutline *outline, NPP instance, slim_handle in_objectvalue);
/* return slim_true if there is no other reference, so that OIPFInstance could be unregistered as well */
slim_bool TDOMExtObjectHolder_UnregisterObjectValueByDomObj(TDOMExt_ObjectHolder self, TDOMObj in_obj, slim_handle in_objectvalue);
slim_bool TDOMExtObjectHolder_UnregisterObjectValueByNPP(TDOMExt_ObjectHolder self, NPP instance, slim_handle in_objectvalue);
slim_bool TDOMExt_GetInterfaceIDFromMIMEType(slim_char* in_mime, slim_int in_mimelen, slim_int* out_iftype);
#ifdef STB_PATCHES_HBBTV_QUEUE
TDOMObj* TDOMExtObjectHolder_FindObject(TDOMExt_ObjectHolder self, slim_pix in_outline_pix, TPageOutline *outline);
#endif /* STB_PATCHES_HBBTV_QUEUE */

void TDOMExt_PluginObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj, slim_int in_classid);

void DOMBind_Ext_CallCreator(TScriptEngine in_engine, TDOMObj in_obj, slim_pix in_tree_pix, TPageOutline *outline, slim_int in_reason, slim_int in_ifTypeId);
void DOMBind_Ext_CallDestructor(TScriptEngineClass *in_engine, TDOMObj in_obj);

#endif
