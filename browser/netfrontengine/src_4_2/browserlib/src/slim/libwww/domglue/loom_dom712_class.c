/*
	loom_dom712_class.c
	Copyright(c) 2009-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/loom_vocab_dom712class.h>

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM jsFObjectClass TDOMObj_DOMObj_HTMLObjectElement_gClass;


#ifdef SLIM_CONFIG_LOOM

SII_ROM jsFObjectClass TDOMObj_DOMObj_ArrayBuffer_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM712CLASS_ArrayBuffer
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ArrayBufferView_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM712CLASS_ArrayBufferView
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Int8Array_gClass = {
	&TDOMObj_DOMObj_ArrayBufferView_gClass,
	LOOM_VCNAM_DOM712CLASS_Int8Array
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Uint8Array_gClass = {
	&TDOMObj_DOMObj_ArrayBufferView_gClass,
	LOOM_VCNAM_DOM712CLASS_Uint8Array
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Int16Array_gClass = {
	&TDOMObj_DOMObj_ArrayBufferView_gClass,
	LOOM_VCNAM_DOM712CLASS_Int16Array
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Uint16Array_gClass = {
	&TDOMObj_DOMObj_ArrayBufferView_gClass,
	LOOM_VCNAM_DOM712CLASS_Uint16Array
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Int32Array_gClass = {
	&TDOMObj_DOMObj_ArrayBufferView_gClass,
	LOOM_VCNAM_DOM712CLASS_Int32Array
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Uint32Array_gClass = {
	&TDOMObj_DOMObj_ArrayBufferView_gClass,
	LOOM_VCNAM_DOM712CLASS_Uint32Array
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLFloatArray_gClass = {
	&TDOMObj_DOMObj_ArrayBufferView_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLFloatArray
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Float32Array_gClass = {
	&TDOMObj_DOMObj_ArrayBufferView_gClass,
	LOOM_VCNAM_DOM712CLASS_Float32Array
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Float64Array_gClass = {
	&TDOMObj_DOMObj_ArrayBufferView_gClass,
	LOOM_VCNAM_DOM712CLASS_Float64Array
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DataView_gClass = {
	&TDOMObj_DOMObj_ArrayBufferView_gClass,
	LOOM_VCNAM_DOM712CLASS_DataView
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLContextAttributes_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLContextAttributes
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLObject_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLObject
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLBuffer_gClass = {
	&TDOMObj_DOMObj_WebGLObject_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLBuffer
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLFramebuffer_gClass = {
	&TDOMObj_DOMObj_WebGLObject_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLFramebuffer
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLProgram_gClass = {
	&TDOMObj_DOMObj_WebGLObject_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLProgram
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLRenderbuffer_gClass = {
	&TDOMObj_DOMObj_WebGLObject_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLRenderbuffer
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLShader_gClass = {
	&TDOMObj_DOMObj_WebGLObject_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLShader
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLTexture_gClass = {
	&TDOMObj_DOMObj_WebGLObject_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLTexture
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLUniformLocation_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLUniformLocation
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLActiveInfo_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLActiveInfo
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLRenderingContext_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLRenderingContext
};
extern SII_ROM jsFObjectClass TDOMObj_DOMObj_Event_gClass;
SII_ROM jsFObjectClass TDOMObj_DOMObj_WebGLContextEvent_gClass = {
	&TDOMObj_DOMObj_Event_gClass,
	LOOM_VCNAM_DOM712CLASS_WebGLContextEvent
};


SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMObj_DOM712CLASS_gVTableArray[] = {
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_ArrayBuffer_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_ArrayBufferView_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Int8Array_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Uint8Array_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Int16Array_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Uint16Array_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Int32Array_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Uint32Array_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLFloatArray_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Float32Array_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Float64Array_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_DataView_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLContextAttributes_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLObject_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLBuffer_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLFramebuffer_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLProgram_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLRenderbuffer_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLShader_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLTexture_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLUniformLocation_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLActiveInfo_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLRenderingContext_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_WebGLContextEvent_gClass,
    },
};

void
TDOMModuleEntry_SetDOM712ClassTable(TDOMModuleEntry *self)
{
    self->fIFClassTable = (jsFCellObject_vtbl *)TDOMObj_DOM712CLASS_gVTableArray;
}

#endif /* SLIM_CONFIG_LOOM */


SLIM_END_C_LINKAGE

