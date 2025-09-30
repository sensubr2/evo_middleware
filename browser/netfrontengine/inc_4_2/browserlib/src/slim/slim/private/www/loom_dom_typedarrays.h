/*
	slim_dom_xmlhttprequest.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_USE_TYPEDARRAYS

struct ArrayBufferInfo_{
slim_handle farray;
slim_int fbyteLength;
};
typedef struct ArrayBufferInfo_ ArrayBufferInfo;


struct WebGLArrayInfo_ {
	slim_int fbyteLength; /*=total buffer size - byte offset*/
	slim_int fbyteOffset;
	slim_int fcount;
	slim_int fcellSize;
	slim_int fmaxCount; /*fmaxCount=-1 => fmaxCount disabled*/
	slim_handle farray;
	slim_handle fNaNarray;
	slim_bool fBufferUseCnt;
};
typedef struct WebGLArrayInfo_ WebGLArrayInfo;
#endif /*SLIM_CONFIG_USE_WEBGL*/
slim_int String_Contains(unsigned char* s,int length);

slim_int String_Contains(unsigned char* s,slim_int length);

void String_ToInt32Array(unsigned char* s,slim_int length,slim_int *array,slim_int arrayLength);

void String_ToWordArray(unsigned char* s,slim_int length,slim_word *array,slim_int arrayLength);

slim_bool String_ToInt(unsigned char* s,int length,int* outVal);

slim_bool String_ToUInt(unsigned char* s,int length,unsigned int* outVal);

void String_ToTinyArray(unsigned char* s,int length,slim_tiny* array, slim_int arrayLength);

void String_ToByteArray(unsigned char* s,int length,slim_byte *array,slim_int arrayLength);

void String_ToHalfArray(unsigned char* s,int length,slim_half *array,slim_int arrayLength);

void String_ToShortArray(unsigned char* s,int length,slim_short *array,slim_int arrayLength);

slim_double power_of_10(slim_int power);

void String_ToFloat32Array(unsigned char* s,int length,slim_float* floatArray, slim_int arrayLength);

void String_ToFloat64Array(unsigned char* s,int length,slim_double* doubleArray,slim_double* NaNArray, slim_int arrayLength);

slim_int String_length(unsigned char* s);
void
DOMUtil_TypedArray_Destructor(TDOMBindTypedArraysObjEntry *self, TDOMBind *in_bind);
void
DOMUtil_Method_NewArrayBuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOMUtil_Method_NewArrayBufferView(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOMUtil_Method_NewInt8Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOMUtil_Method_NewUint8Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOMUtil_Method_NewInt16Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOMUtil_Method_NewUint16Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOMUtil_Method_NewInt32Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOMUtil_Method_NewUint32Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOMUtil_Method_NewFloat32Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOMUtil_Method_NewFloat64Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOMUtil_Method_NewDataView(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void 
DOMBind_TypedArrays_Initialize(TDOMBindClass *in_class, TScriptEngineClass *in_engine_class);

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

