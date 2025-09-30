/*
	loom_jscontext.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_CONTEXT_H
#define LOOM_JS_CONTEXT_H

SLIM_BEGIN_C_LINKAGE

enum {
	JS_CONTEXT_PROTO_NOSTORE = -1, 
	JS_CONTEXT_PROTO_PROGRESSIVE_FX = 0,
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
	JS_CONTEXT_PROTO_JSCUSTOM,
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
	JS_CONTEXT_PROTO_TYPES
};

struct iTJSContext_ {
    TJSObject fContextObject;
    TJSClass *fClass;
    slim_opaque fHostContext; /* [loom] jsbFHostContext */
	slim_opaque fJSPrototype[JS_CONTEXT_PROTO_TYPES]; /* [loom] jsFCellObject */
    slim_opaque fUserData;
	slim_int fCharSet;
	sii_int fSIICharSet;
	TJSContext fNext;
};

/* TJSBindContext */
TJSBindContext JSBindContext_New(TJSClass *in_class);
void TJSBindContext_Delete(TJSBindContext self);

/* TJSContext */
TJSContext JSContext_New(TJSClass *in_class, slim_int in_charset);
void TJSContext_Delete(TJSContext self);

#ifdef SLIM_CONFIG_DEBUG
slim_int TJSContext_CharSet(TJSContext self);
TJSObject TJSContext_ContextObject(TJSContext self);
TJSObject TJSContext_GObj(TJSContext self);
TJSClass* TJSContext_JSClass(TJSContext self);
TJSObject TJSContext_Prototype(TJSContext self, slim_int in_ix);
void TJSContext_SetUserData(TJSContext self, slim_opaque in_userdata);
slim_opaque TJSContext_UserData(TJSContext self);
void TJSContext_SetCharSet(TJSContext self, slim_int in_charset);
#else /* else SLIM_CONFIG_DEBUG */
#define TJSContext_CharSet(self)				((self)->fCharSet)
#define TJSContext_ContextObject(self)			((self)->fContextObject)
#define TJSContext_GObj(self)					((TJSObject)((jsbFHostContext*)(self)->fHostContext)->fDefaultState->fGlobalObject)
#define TJSContext_JSClass(self)				((self)->fClass)
#define TJSContext_Prototype(self, ix)			(slim_nil)
#define TJSContext_SetUserData(self, userdata)	((self)->fUserData = (userdata))
#define TJSContext_UserData(self)				((self)->fUserData)
#define TJSContext_SetCharSet(self, charset)	((self)->fCharSet = (charset))
#endif /* end SLIM_CONFIG_DEBUG */

#ifdef SLIM_CONFIG_DEBUG
slim_int TJSContext_SIICharSet(TJSContext self);
#else
#define TJSContext_SIICharSet(self) ((self)->fSIICharSet)
#endif

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_CONTEXT_H */
