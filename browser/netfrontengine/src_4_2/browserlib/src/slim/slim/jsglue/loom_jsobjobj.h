/*
	loom_jsobjobj.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_OBJOBJ_H
#define LOOM_JS_OBJOBJ_H

SLIM_BEGIN_C_LINKAGE

/* TJSDelayCCodeObject */
slim_bool JSDelayCCodeObject_New(TJSThread in_thrd, TJSObject in_proto_obj, jsbFString *in_id, TJSDelayCCodeObject *in_delay_obj, jsFValue *out_v);

/* TJSGlobalObject */
void TJSGlobalObject_eval(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_argv);

/* TJSObjectObject */
#define JSObjectObject__ValueVTable jsFCellObject__ValueVTable

#define JSObjectObject__Tidy JSObject__Tidy

#define JSObjectObject__CountChildCells JSObject__CountChildCells

#define JSObjectObject__GetNthField JSObject__GetNthField

#define JSObjectObject__DefaultValue jsFCellObject__DefaultValue

#define JSObjectObject__Construct jsFCellObject__Construct

#define JSObjectObject__Call jsFCellObject__Call

#define JSObjectObject__ExecProgress jsFCellObject__ExecProgress

#define JSObjectObject__HasInstance jsFCellObject__HasInstance

#define JSObjectObject__GetEqValue jsFCellObject__GetEqValue

jsFPropertyRef_EError JSObjectObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);

jsFPropertyRef_EError JSObjectObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);

jsFCellObject* JSObjectObject__InitialPrototype(jsFCellObject *self, jsFState *in_js);

sii_bool JSObjectObject__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype);

TJSObject JSObjectObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_int TJSObjectObject_DefineGetterSetter(TJSThread in_thread, TJSObject self, TFixedString in_prop, TJSObject in_getter_object, TJSObject in_setter_object);
void TJSObjectObject_Finalize(TJSClass *in_class, TJSObject in_obj);
slim_bool JSObjectObject_Initialize(TJSObject self, jsFState *in_js, TJSClass *in_class, TJSObject in_context_object);

sii_bool jsFOwnPropertyRef__PutNone(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_OBJOBJ_H */
