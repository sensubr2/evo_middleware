/*
	slim_dom_ext_framework.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOM_EXT_FRAMEWORK_H
#define SLIM_DOM_EXT_FRAMEWORK_H

#ifdef SLIM_CONFIG_USE_HBBTV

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
#define SLIM_DOMEXT_MAX_MIMETYPES_PER_PLUGIN (9)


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
	slim_char	*fName;
	slim_int	fLen;
	js_ccode	fCCodeProc;
	slim_int	fArgc; 
};
typedef struct TDOMExtMethod_ TDOMExtMethod;

typedef enum TDOMObjCreationReason_
{
	SLIM_DOMEXT_CREATIONREASON_TEMP,
	SLIM_DOMEXT_CREATIONREASON_NONE, /* Ugh! TEMPORARY This must be removed everywhere */
	SLIM_DOMEXT_CREATIONREASON_NEW, /* JavaScript object is created by using new Xxx() */
	SLIM_DOMEXT_CREATIONREASON_CHANNELCONFIG_CHANNELLIST,
	SLIM_DOMEXT_CREATIONREASON_CHANNELLIST_CHANNEL,
	SLIM_DOMEXT_CREATIONREASON_EXTERNAL_CHANNEL,
	SLIM_DOMEXT_CREATIONREASON_EXTERNAL_DRMCONTROLINFORMATION,
	SLIM_DOMEXT_CREATIONREASON_DOWNLOADMANAGER_GETDOWNLOADS,
	SLIM_DOMEXT_CREATIONREASON_DOWNLOADMANAGER_CREATEFILTEREDLIST,
	SLIM_DOMEXT_CREATIONREASON_DOWNLOADMANAGER_ONDOWNLOADSTATECHANGE,
	SLIM_DOMEXT_CREATIONREASON_DOWNLOADCOLLECTION_DOWNLOAD,
	SLIM_DOMEXT_CREATIONREASON_DOWNLOAD_PARENTALRATINGS,
	SLIM_DOMEXT_CREATIONREASON_PARENTALRATINGSCHEME_THRESHOLD,
	SLIM_DOMEXT_CREATIONREASON_PROGRAMME_PARENTALRATING,
	SLIM_DOMEXT_CREATIONREASON_APPLICATIONMANAGER_GETOWNERAPPLICATION,
	SLIM_DOMEXT_CREATIONREASON_APPLICATIONMANAGER_GETCHILDAPPLICATIONS,
	SLIM_DOMEXT_CREATIONREASON_CREATEAPPLICATION_WITHAPPID,
	SLIM_DOMEXT_CREATIONREASON_DRMCONTROLINFOCOLLECTION,
	SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_CURRENTCHANNEL,
	SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_ONPARENTALRATINGCHANGE,
	SLIM_DOMEXT_CREATIONREASON_APPLICATIONPRIVATEDATA_CURRENTCHANNEL
		
		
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
	slim_char *fMIMETypes[SLIM_DOMEXT_MAX_MIMETYPES_PER_PLUGIN];
	slim_char *fMIMEExtensions[SLIM_DOMEXT_MAX_MIMETYPES_PER_PLUGIN];
	slim_char *fMIMEFileOpen[SLIM_DOMEXT_MAX_MIMETYPES_PER_PLUGIN];
	slim_int fNumMimeTypes;
} TDOMExtMimeTypeList;

struct TDOMExtClassEntry_ {
	slim_int		        fClassID; /* SLIM_OBJCLASS_DOM_OBJECT .. SLIM_OBJCLASS_DOM_enums */
	slim_char			*fClassName;
	slim_int			fClassNameLen;
	slim_int			fClassType; /* SLIM_DOMEXT_CLASS_TYPE_FLAG_XXX */
	TDOMExtMimeTypeList		fMIMETypeList;
	TDOMExt_RegisterPlugin		fPluginRegistrar;
	TDOMExtClassInitializer		fInitializer;
	const TDOMExtMethod		*fMethods;
	slim_int			fMethodsCount;
	const TDOMExtAttribute		*fAttributes;
	slim_int			fAttributesCount;
	TDOMExtClassAttributeGet	fAttributeGetter;
	TDOMExtClassAttributeSet	fAttributeSetter;
	js_method_construct		fConstructor;
	js_method_finalize		fDestructor;
	TDOMExtObjCreator		fCreator;
	TDOMExtObjArrayNotation         fArrayNotation;
	TDOMExtNewProtoInstanceForIndex fProtoInstanceForIndex;
};
typedef struct TDOMExtClassEntry_ TDOMExtClassEntry;

slim_bool DOMBind_Ext_FindAndInstantiate(TDOMBindClass *self, TScriptEngine in_engine,
										 slim_pix in_window_pix, TFixedString in_prop,
										 TDOMValue *out_val, slim_int *out_err);
slim_pix
DOMBind_NewValidWindow(TDOMBindClass *in_class, TBrowserPane *in_pane);
slim_int
DOMBind_Ext_New(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMValue *out_val,
				slim_int idx);
void
TDOMExt_RegisterInstance(NPP instance, OipfInstanceType in_type);
void
TDOMExt_UnregisterInstance(NPP instance);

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
DOMExt_NewProtoInstance(TScriptEngine self, slim_int in_classSeqID, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason);
TDOMObj
DOMExt_NewMIMEObj(TScriptEngine in_engine, slim_int in_classSeqID);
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


#define SLIM_DOM_EXT_APPLICATION_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_APPLICATIONCOLLECTION_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONCOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_APPLICATIONMANAGER_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONMANAGER-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_APPLICATIONPRIVATEDATA_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONPRIVATEDATA-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_AVCOMPONENT_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_AVCOMPONENT-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_CAPABILITIES_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_CAPABILITIES-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_CHANNEL_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNEL-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_CHANNELCONFIG_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNELCONFIG-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_CHANNELLIST_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNELLIST-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_CONFIGURATION_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_CONFIGURATION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_CONFIGURATIONPLUGIN_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_CONFIGURATIONPLUGIN-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_DISCINFO_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_DISCINFO-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_DOWNLOAD_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOAD-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_DOWNLOADCOLLECTION_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADCOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_DOWNLOADMANAGER_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADMANAGER-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_DOWNLOADTRIGGER_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADTRIGGER-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_DRMAGENT_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_DRMAGENT-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_DRMCONTROLINFOCOLLECTION_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_DRMCONTROLINFOCOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_DRMCONTROLINFORMATION_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_DRMCONTROLINFORMATION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_KEYEVENT_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_KEYEVENT-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_KEYSET_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_KEYSET-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_OBJECTFACTORY_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_OBJECTFACTORY-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_PARENTALCONTROLMANAGER_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALCONTROLMANAGER-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_PARENTALRATING_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATING-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_PARENTALRATINGCOLLECTION_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGCOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_PARENTALRATINGSCHEME_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGSCHEME-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_PARENTALRATINGSCHEMECOLLECTION_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGSCHEMECOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_PROGRAMME_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_PROGRAMME-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_PROGRAMMECOLLECTIONCLASS_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_PROGRAMMECOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_VIDEOBROADCAST_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_VIDEOBROADCAST-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
#define SLIM_DOM_EXT_AV_STREAM_CONTROL_SEQID (SLIM_OBJCLASS_DOM_EXT_OIPF_AV_STREAM_CONTROL-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)

#endif /*SLIM_CONFIG_USE_HBBTV*/

#endif
