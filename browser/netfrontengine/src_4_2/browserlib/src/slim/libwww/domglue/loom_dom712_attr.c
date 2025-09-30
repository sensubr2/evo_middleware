/*
	loom_dom712_attr.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/dombind.h>
#include <slim/private/www/loom_dom_typedarrays.h>
#include <slim/webgl/webgl_peer.h>
#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_USE_WEBGL

#define TDOM0AttrInfo_GetItemName(self)	(DOM0AttrInfo_GetItemName((self)->fBase.fID))
#define TDOM0AttrInfo_GetAsciiItemName(self)	(DOM0AttrInfo_GetAsciiItemName((self)->fBase.fID))

slim_bool
DOM712_ROAttr_SimpleObj(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM712AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int attr_iftype = in_info->fAttrIFType;
	

	if(attr_iftype==SLIM_DOM712_IF_ArrayBuffer)
	{
		slim_handle hdestinfo,hsourceinfo;
		WebGLArrayInfo *destinfo,*sourceinfo;
		TDOMObj obj;
		TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);


		SLIM_ENTER(DOM712_ROAttr_SimpleObj);
		SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM712_ROAttr_SimpleObj"));
		/* 
	        Readonly attribute
		    ArrayBufferView          ::buffer(ArrayBuffer)
			WebGLRenderingContext    ::canvas(HTMLCanvasElement)
		*/
		SLIM_ASSERT(in_get);

		hsourceinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		sourceinfo =(WebGLArrayInfo*)slim_handle_lock(hsourceinfo);

		hdestinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
		if(!hdestinfo){
			slim_handle_unlock(hsourceinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return slim_true;
		}
		destinfo=(WebGLArrayInfo*)slim_handle_lock(hdestinfo);

		destinfo->fbyteLength=sourceinfo->fbyteLength;
		destinfo->farray=sourceinfo->farray;
		destinfo->fBufferUseCnt=slim_false;
		slim_handle_unlock(hdestinfo);
		slim_handle_unlock(hsourceinfo);
		{
			TDOMBindClass *bind_class;
			slim_pix window_pix;
			bind_class = TScriptEngineClass_GetBindClass(engine_class);
			window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
			obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hdestinfo, slim_nil,SLIM_DOM712_IF_ArrayBuffer);
			if (TDOMObj_IsNil(obj))
			{
				TScriptEngine_SetReturn_null(in_engine);
				return slim_true;
			}
			TDOMObj_SetWebGLObjectValue(engine_class,obj,hdestinfo);
		}
		TDOMValue_SetObj(out_val,engine_class, obj);
		return slim_true;
	}
	else if (attr_iftype==SLIM_DOM1_IF_HTMLCanvasElement && in_objiftype==SLIM_DOM712_IF_WebGLRenderingContext)
	{
		if(in_info == SLIM_TOKEN_DOM712A_canvas)
		{
			slim_handle hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
			TWEBGLinstanceID *iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
			/*iWebGLInstanceID->fcanvas_pix;*/
			
			TDOMValue_SetObj(out_val,TScriptEngine_Class(in_engine), iWebGLInstanceID->canvasObj);
			slim_handle_unlock(hWebGLInstanceID);
			//	TScriptEngine_SetReturn_obj(in_engine,(TDOMObj)iWebGLInstanceID->canvasObj);
			return slim_true;
			SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
			TDOMBind_CreateSimpleObj(TDOMObj_GetBind(TScriptEngine_Class(in_engine), in_obj), in_engine, in_obj,
				&SLIM_TOKEN_DOM712M_createFramebuffer->fBase, /* this is wrong, but not problematic */
		SLIM_DOM_READWRITE, slim_false, SLIM_DOM1_IF_HTMLCanvasElement, slim_nil);
			return (!TDOMObj_IsNil(in_obj));
		}
	}

	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
	return CreateSimpleObj(attr_iftype, SLIM_DOM_READWRITE, slim_true);

}


slim_bool
DOM712_ROAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM712AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM712_ROAttr_DOMString);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM712_ROAttr_DOMString"));
    /* 
        Readonly attribute
        WebGLActiveInfo          ::name
        WebGLContextEvent        ::statusMessage
    */
    SLIM_ASSERT(in_get);

	if(in_objiftype==SLIM_DOM712_IF_WebGLActiveInfo)
	{
		if(in_info == SLIM_TOKEN_DOM712A_name)
		{
			
			slim_handle hWebGLActiveInfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
			TWEBGLActiveInfo* iWebGLActiveInfo =(TWEBGLActiveInfo*)slim_handle_lock(hWebGLActiveInfo);
			TDOMString name=iWebGLActiveInfo->fname;
			slim_handle_unlock(hWebGLActiveInfo); 
			return TDOMValue_SetDOMString(in_engine,out_val,name);
		}
	}
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}


slim_bool
DOM712_ROAttr_long(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM712AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM712_ROAttr_long);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM712_ROAttr_long"));
    /* 
        Readonly attribute
        WebGLActiveInfo          ::size
    */
    SLIM_ASSERT(in_get);
	if (in_objiftype==SLIM_DOM712_IF_WebGLRenderingContext)
	{
		slim_handle hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		TWEBGLinstanceID *iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		slim_int ret;
		if(in_info == SLIM_TOKEN_DOM712A_drawingBufferHeight)
		{
			
			//TODO:
			ret=TDOMValue_SetInt(in_engine, out_val, iWebGLInstanceID->fheight);
			slim_handle_unlock(hWebGLInstanceID);
			return ret;
		}
		else if(in_info == SLIM_TOKEN_DOM712A_drawingBufferWidth)
		{
		
			//TODO:
			ret= TDOMValue_SetInt(in_engine, out_val, iWebGLInstanceID->fwidth);
			slim_handle_unlock(hWebGLInstanceID);
			return ret;
		}
		else if(in_info==SLIM_TOKEN_DOM712A_BROWSER_DEFAULT_WEBGL)
		{
			
			ret= TDOMValue_SetInt(in_engine, out_val, 0x9244);
			slim_handle_unlock(hWebGLInstanceID);
			return ret;
		}
	}
	else if(in_objiftype==SLIM_DOM712_IF_WebGLActiveInfo)
	{
		if(in_info == SLIM_TOKEN_DOM712A_size)
		{

			slim_handle hWebGLActiveInfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
			TWEBGLActiveInfo* iWebGLActiveInfo =(TWEBGLActiveInfo*)slim_handle_lock(hWebGLActiveInfo);
			slim_int size=iWebGLActiveInfo->fsize;
			slim_handle_unlock(hWebGLActiveInfo);

			return TDOMValue_SetInt(in_engine, out_val, size);
		}
	}
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}

slim_bool
DOM712_ROAttr_unsignedlong(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM712AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{

	WebGLArrayInfo * info;
	TDOMBindClass *bind_class;
	TScriptEngineClass  * engine_class;
    SLIM_ENTER(DOM712_ROAttr_unsignedlong);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM712_ROAttr_unsignedlong"));
	
	
    /* 
        Readonly attribute
        ArrayBuffer              ::byteLength
        ArrayBufferView          ::byteLength, byteOffset
        Float32Array             ::length
        Float64Array             ::length
        Int16Array               ::length
        Int32Array               ::length
        Int8Array                ::length
        Uint16Array              ::length
        Uint32Array              ::length
        Uint8Array               ::length
        WebGLActiveInfo          ::type
    */
	if(in_objiftype==SLIM_DOM712_IF_WebGLRenderingContext)
	{
	slim_int ret_val;
	
	if(in_info == SLIM_TOKEN_DOM712A_SHADER_COMPILER 				     ){ret_val= 0x8DFA;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_BUFFER_BIT               ){ret_val= 0x00000100;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_BUFFER_BIT             ){ret_val= 0x00000400;}
    else if(in_info == SLIM_TOKEN_DOM712A_COLOR_BUFFER_BIT               ){ret_val= 0x00004000;}
    else if(in_info == SLIM_TOKEN_DOM712A_POINTS                         ){ret_val= 0x0000;}
    else if(in_info == SLIM_TOKEN_DOM712A_LINES                          ){ret_val= 0x0001;}
    else if(in_info == SLIM_TOKEN_DOM712A_LINE_LOOP                      ){ret_val= 0x0002;}
    else if(in_info == SLIM_TOKEN_DOM712A_LINE_STRIP                     ){ret_val= 0x0003;}
    else if(in_info == SLIM_TOKEN_DOM712A_TRIANGLES                      ){ret_val= 0x0004;}
    else if(in_info == SLIM_TOKEN_DOM712A_TRIANGLE_STRIP                 ){ret_val= 0x0005;}
    else if(in_info == SLIM_TOKEN_DOM712A_TRIANGLE_FAN                   ){ret_val= 0x0006;}
    else if(in_info == SLIM_TOKEN_DOM712A_ZERO                           ){ret_val= 0;}
    else if(in_info == SLIM_TOKEN_DOM712A_ONE                            ){ret_val= 1;}
    else if(in_info == SLIM_TOKEN_DOM712A_SRC_COLOR                      ){ret_val= 0x0300;}
    else if(in_info == SLIM_TOKEN_DOM712A_ONE_MINUS_SRC_COLOR            ){ret_val= 0x0301;}
    else if(in_info == SLIM_TOKEN_DOM712A_SRC_ALPHA                      ){ret_val= 0x0302;}
    else if(in_info == SLIM_TOKEN_DOM712A_ONE_MINUS_SRC_ALPHA            ){ret_val= 0x0303;}
    else if(in_info == SLIM_TOKEN_DOM712A_DST_ALPHA                      ){ret_val= 0x0304;}
    else if(in_info == SLIM_TOKEN_DOM712A_ONE_MINUS_DST_ALPHA            ){ret_val= 0x0305;}
    else if(in_info == SLIM_TOKEN_DOM712A_DST_COLOR                      ){ret_val= 0x0306;}
    else if(in_info == SLIM_TOKEN_DOM712A_ONE_MINUS_DST_COLOR            ){ret_val= 0x0307;}
    else if(in_info == SLIM_TOKEN_DOM712A_SRC_ALPHA_SATURATE             ){ret_val= 0x0308;}
    else if(in_info == SLIM_TOKEN_DOM712A_FUNC_ADD                       ){ret_val= 0x8006;}
    else if(in_info == SLIM_TOKEN_DOM712A_BLEND_EQUATION                 ){ret_val= 0x8009;}
    else if(in_info == SLIM_TOKEN_DOM712A_BLEND_EQUATION_RGB             ){ret_val= 0x8009;}
    else if(in_info == SLIM_TOKEN_DOM712A_BLEND_EQUATION_ALPHA           ){ret_val= 0x883D;}
    else if(in_info == SLIM_TOKEN_DOM712A_FUNC_SUBTRACT                  ){ret_val= 0x800A;}
    else if(in_info == SLIM_TOKEN_DOM712A_FUNC_REVERSE_SUBTRACT          ){ret_val= 0x800B;}
    else if(in_info == SLIM_TOKEN_DOM712A_BLEND_DST_RGB                  ){ret_val= 0x80C8;}
    else if(in_info == SLIM_TOKEN_DOM712A_BLEND_SRC_RGB                  ){ret_val= 0x80C9;}
    else if(in_info == SLIM_TOKEN_DOM712A_BLEND_DST_ALPHA                ){ret_val= 0x80CA;}
    else if(in_info == SLIM_TOKEN_DOM712A_BLEND_SRC_ALPHA                ){ret_val= 0x80CB;}
    else if(in_info == SLIM_TOKEN_DOM712A_CONSTANT_COLOR                 ){ret_val= 0x8001;}
    else if(in_info == SLIM_TOKEN_DOM712A_ONE_MINUS_CONSTANT_COLOR       ){ret_val= 0x8002;}
    else if(in_info == SLIM_TOKEN_DOM712A_CONSTANT_ALPHA                 ){ret_val= 0x8003;}
    else if(in_info == SLIM_TOKEN_DOM712A_ONE_MINUS_CONSTANT_ALPHA       ){ret_val= 0x8004;}
    else if(in_info == SLIM_TOKEN_DOM712A_BLEND_COLOR                    ){ret_val= 0x8005;}
    else if(in_info == SLIM_TOKEN_DOM712A_ARRAY_BUFFER                   ){ret_val= 0x8892;}
    else if(in_info == SLIM_TOKEN_DOM712A_ELEMENT_ARRAY_BUFFER           ){ret_val= 0x8893;}
    else if(in_info == SLIM_TOKEN_DOM712A_ARRAY_BUFFER_BINDING           ){ret_val= 0x8894;}
    else if(in_info == SLIM_TOKEN_DOM712A_ELEMENT_ARRAY_BUFFER_BINDING   ){ret_val= 0x8895;}
    else if(in_info == SLIM_TOKEN_DOM712A_STREAM_DRAW                    ){ret_val= 0x88E0;}
    else if(in_info == SLIM_TOKEN_DOM712A_STATIC_DRAW                    ){ret_val= 0x88E4;}
    else if(in_info == SLIM_TOKEN_DOM712A_DYNAMIC_DRAW                   ){ret_val= 0x88E8;}
    else if(in_info == SLIM_TOKEN_DOM712A_BUFFER_SIZE                    ){ret_val= 0x8764;}
    else if(in_info == SLIM_TOKEN_DOM712A_BUFFER_USAGE                   ){ret_val= 0x8765;}
    else if(in_info == SLIM_TOKEN_DOM712A_CURRENT_VERTEX_ATTRIB          ){ret_val= 0x8626;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRONT                          ){ret_val= 0x0404;}
    else if(in_info == SLIM_TOKEN_DOM712A_BACK                           ){ret_val= 0x0405;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRONT_AND_BACK                 ){ret_val= 0x0408;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_2D                     ){ret_val= 0x0DE1;}
    else if(in_info == SLIM_TOKEN_DOM712A_CULL_FACE                      ){ret_val= 0x0B44;}
    else if(in_info == SLIM_TOKEN_DOM712A_BLEND                          ){ret_val= 0x0BE2;}
    else if(in_info == SLIM_TOKEN_DOM712A_DITHER                         ){ret_val= 0x0BD0;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_TEST                   ){ret_val= 0x0B90;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_TEST                     ){ret_val= 0x0B71;}
    else if(in_info == SLIM_TOKEN_DOM712A_SCISSOR_TEST                   ){ret_val= 0x0C11;}
    else if(in_info == SLIM_TOKEN_DOM712A_POLYGON_OFFSET_FILL            ){ret_val= 0x8037;}
    else if(in_info == SLIM_TOKEN_DOM712A_SAMPLE_ALPHA_TO_COVERAGE       ){ret_val= 0x809E;}
    else if(in_info == SLIM_TOKEN_DOM712A_SAMPLE_COVERAGE                ){ret_val= 0x80A0;}
    else if(in_info == SLIM_TOKEN_DOM712A_NO_ERROR                       ){ret_val= 0;}
    else if(in_info == SLIM_TOKEN_DOM712A_INVALID_ENUM                   ){ret_val= 0x0500;}
    else if(in_info == SLIM_TOKEN_DOM712A_INVALID_VALUE                  ){ret_val= 0x0501;}
    else if(in_info == SLIM_TOKEN_DOM712A_INVALID_OPERATION              ){ret_val= 0x0502;}
    else if(in_info == SLIM_TOKEN_DOM712A_OUT_OF_MEMORY                  ){ret_val= 0x0505;}
    else if(in_info == SLIM_TOKEN_DOM712A_CW                             ){ret_val= 0x0900;}
    else if(in_info == SLIM_TOKEN_DOM712A_CCW                            ){ret_val= 0x0901;}
    else if(in_info == SLIM_TOKEN_DOM712A_LINE_WIDTH                     ){ret_val= 0x0B21;}
    else if(in_info == SLIM_TOKEN_DOM712A_ALIASED_POINT_SIZE_RANGE       ){ret_val= 0x846D;}
    else if(in_info == SLIM_TOKEN_DOM712A_ALIASED_LINE_WIDTH_RANGE       ){ret_val= 0x846E;}
    else if(in_info == SLIM_TOKEN_DOM712A_CULL_FACE_MODE                 ){ret_val= 0x0B45;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRONT_FACE                     ){ret_val= 0x0B46;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_RANGE                    ){ret_val= 0x0B70;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_WRITEMASK                ){ret_val= 0x0B72;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_CLEAR_VALUE              ){ret_val= 0x0B73;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_FUNC                     ){ret_val= 0x0B74;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_CLEAR_VALUE            ){ret_val= 0x0B91;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_FUNC                   ){ret_val= 0x0B92;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_FAIL                   ){ret_val= 0x0B94;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_PASS_DEPTH_FAIL        ){ret_val= 0x0B95;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_PASS_DEPTH_PASS        ){ret_val= 0x0B96;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_REF                    ){ret_val= 0x0B97;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_VALUE_MASK             ){ret_val= 0x0B93;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_WRITEMASK              ){ret_val= 0x0B98;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_BACK_FUNC              ){ret_val= 0x8800;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_BACK_FAIL              ){ret_val= 0x8801;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_BACK_PASS_DEPTH_FAIL   ){ret_val= 0x8802;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_BACK_PASS_DEPTH_PASS   ){ret_val= 0x8803;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_BACK_REF               ){ret_val= 0x8CA3;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_BACK_VALUE_MASK        ){ret_val= 0x8CA4;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_BACK_WRITEMASK         ){ret_val= 0x8CA5;}
    else if(in_info == SLIM_TOKEN_DOM712A_VIEWPORT                       ){ret_val= 0x0BA2;}
    else if(in_info == SLIM_TOKEN_DOM712A_SCISSOR_BOX                    ){ret_val= 0x0C10;}
    else if(in_info == SLIM_TOKEN_DOM712A_COLOR_CLEAR_VALUE              ){ret_val= 0x0C22;}
    else if(in_info == SLIM_TOKEN_DOM712A_COLOR_WRITEMASK                ){ret_val= 0x0C23;}
    else if(in_info == SLIM_TOKEN_DOM712A_UNPACK_ALIGNMENT               ){ret_val= 0x0CF5;}
    else if(in_info == SLIM_TOKEN_DOM712A_PACK_ALIGNMENT                 ){ret_val= 0x0D05;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_TEXTURE_SIZE               ){ret_val= 0x0D33;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_VIEWPORT_DIMS              ){ret_val= 0x0D3A;}
    else if(in_info == SLIM_TOKEN_DOM712A_SUBPIXEL_BITS                  ){ret_val= 0x0D50;}
    else if(in_info == SLIM_TOKEN_DOM712A_RED_BITS                       ){ret_val= 0x0D52;}
    else if(in_info == SLIM_TOKEN_DOM712A_GREEN_BITS                     ){ret_val= 0x0D53;}
    else if(in_info == SLIM_TOKEN_DOM712A_BLUE_BITS                      ){ret_val= 0x0D54;}
    else if(in_info == SLIM_TOKEN_DOM712A_ALPHA_BITS                     ){ret_val= 0x0D55;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_BITS                     ){ret_val= 0x0D56;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_BITS                   ){ret_val= 0x0D57;}
    else if(in_info == SLIM_TOKEN_DOM712A_POLYGON_OFFSET_UNITS           ){ret_val= 0x2A00;}
    else if(in_info == SLIM_TOKEN_DOM712A_POLYGON_OFFSET_FACTOR          ){ret_val= 0x8038;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_BINDING_2D             ){ret_val= 0x8069;}
    else if(in_info == SLIM_TOKEN_DOM712A_SAMPLE_BUFFERS                 ){ret_val= 0x80A8;}
    else if(in_info == SLIM_TOKEN_DOM712A_SAMPLES                        ){ret_val= 0x80A9;}
    else if(in_info == SLIM_TOKEN_DOM712A_SAMPLE_COVERAGE_VALUE          ){ret_val= 0x80AA;}
    else if(in_info == SLIM_TOKEN_DOM712A_SAMPLE_COVERAGE_INVERT         ){ret_val= 0x80AB;}
    else if(in_info == SLIM_TOKEN_DOM712A_NUM_COMPRESSED_TEXTURE_FORMATS ){ret_val= 0x86A2;}
    else if(in_info == SLIM_TOKEN_DOM712A_COMPRESSED_TEXTURE_FORMATS     ){ret_val= 0x86A3;}
    else if(in_info == SLIM_TOKEN_DOM712A_DONT_CARE                      ){ret_val= 0x1100;}
    else if(in_info == SLIM_TOKEN_DOM712A_FASTEST                        ){ret_val= 0x1101;}
    else if(in_info == SLIM_TOKEN_DOM712A_NICEST                         ){ret_val= 0x1102;}
    else if(in_info == SLIM_TOKEN_DOM712A_GENERATE_MIPMAP_HINT           ){ret_val= 0x8192;}
    else if(in_info == SLIM_TOKEN_DOM712A_BYTE                           ){ret_val= 0x1400;}
    else if(in_info == SLIM_TOKEN_DOM712A_UNSIGNED_BYTE                  ){ret_val= 0x1401;}
    else if(in_info == SLIM_TOKEN_DOM712A_SHORT                          ){ret_val= 0x1402;}
    else if(in_info == SLIM_TOKEN_DOM712A_UNSIGNED_SHORT                 ){ret_val= 0x1403;}
    else if(in_info == SLIM_TOKEN_DOM712A_INT                            ){ret_val= 0x1404;}
    else if(in_info == SLIM_TOKEN_DOM712A_UNSIGNED_INT                   ){ret_val= 0x1405;}
    else if(in_info == SLIM_TOKEN_DOM712A_FLOAT                          ){ret_val= 0x1406;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_COMPONENT                ){ret_val= 0x1902;}
    else if(in_info == SLIM_TOKEN_DOM712A_ALPHA                          ){ret_val= 0x1906;}
    else if(in_info == SLIM_TOKEN_DOM712A_RGB                            ){ret_val= 0x1907;}
    else if(in_info == SLIM_TOKEN_DOM712A_RGBA                           ){ret_val= 0x1908;}
    else if(in_info == SLIM_TOKEN_DOM712A_LUMINANCE                      ){ret_val= 0x1909;}
    else if(in_info == SLIM_TOKEN_DOM712A_LUMINANCE_ALPHA                ){ret_val= 0x190A;}
    else if(in_info == SLIM_TOKEN_DOM712A_UNSIGNED_SHORT_4_4_4_4         ){ret_val= 0x8033;}
    else if(in_info == SLIM_TOKEN_DOM712A_UNSIGNED_SHORT_5_5_5_1         ){ret_val= 0x8034;}
    else if(in_info == SLIM_TOKEN_DOM712A_UNSIGNED_SHORT_5_6_5           ){ret_val= 0x8363;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAGMENT_SHADER                ){ret_val= 0x8B30;}
    else if(in_info == SLIM_TOKEN_DOM712A_VERTEX_SHADER                  ){ret_val= 0x8B31;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_VERTEX_ATTRIBS             ){ret_val= 0x8869;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_VERTEX_UNIFORM_VECTORS     ){ret_val= 0x8DFB;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_VARYING_VECTORS            ){ret_val= 0x8DFC;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_COMBINED_TEXTURE_IMAGE_UNITS){ret_val= 0x8B4D;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_VERTEX_TEXTURE_IMAGE_UNITS ){ret_val= 0x8B4C;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_TEXTURE_IMAGE_UNITS        ){ret_val= 0x8872;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_FRAGMENT_UNIFORM_VECTORS   ){ret_val= 0x8DFD;}
    else if(in_info == SLIM_TOKEN_DOM712A_SHADER_TYPE                    ){ret_val= 0x8B4F;}
    else if(in_info == SLIM_TOKEN_DOM712A_DELETE_STATUS                  ){ret_val= 0x8B80;}
    else if(in_info == SLIM_TOKEN_DOM712A_LINK_STATUS                    ){ret_val= 0x8B82;}
    else if(in_info == SLIM_TOKEN_DOM712A_VALIDATE_STATUS                ){ret_val= 0x8B83;}
    else if(in_info == SLIM_TOKEN_DOM712A_ATTACHED_SHADERS               ){ret_val= 0x8B85;}
    else if(in_info == SLIM_TOKEN_DOM712A_ACTIVE_UNIFORMS                ){ret_val= 0x8B86;}
/*    else if(in_info == SLIM_TOKEN_DOM712A_ACTIVE_UNIFORM_MAX_LENGTH      ){ret_val= 0x8B87;}*/
    else if(in_info == SLIM_TOKEN_DOM712A_ACTIVE_ATTRIBUTES              ){ret_val= 0x8B89;}
    /*else if(in_info == SLIM_TOKEN_DOM712A_ACTIVE_ATTRIBUTE_MAX_LENGTH    ){ret_val= 0x8B8A;}*/
    else if(in_info == SLIM_TOKEN_DOM712A_SHADING_LANGUAGE_VERSION       ){ret_val= 0x8B8C;}
    else if(in_info == SLIM_TOKEN_DOM712A_CURRENT_PROGRAM                ){ret_val= 0x8B8D;}
    else if(in_info == SLIM_TOKEN_DOM712A_NEVER                          ){ret_val= 0x0200;}
    else if(in_info == SLIM_TOKEN_DOM712A_LESS                           ){ret_val= 0x0201;}
    else if(in_info == SLIM_TOKEN_DOM712A_EQUAL                          ){ret_val= 0x0202;}
    else if(in_info == SLIM_TOKEN_DOM712A_LEQUAL                         ){ret_val= 0x0203;}
    else if(in_info == SLIM_TOKEN_DOM712A_GREATER                        ){ret_val= 0x0204;}
    else if(in_info == SLIM_TOKEN_DOM712A_NOTEQUAL                       ){ret_val= 0x0205;}
    else if(in_info == SLIM_TOKEN_DOM712A_GEQUAL                         ){ret_val= 0x0206;}
    else if(in_info == SLIM_TOKEN_DOM712A_ALWAYS                         ){ret_val= 0x0207;}
    else if(in_info == SLIM_TOKEN_DOM712A_KEEP                           ){ret_val= 0x1E00;}
    else if(in_info == SLIM_TOKEN_DOM712A_REPLACE                        ){ret_val= 0x1E01;}
    else if(in_info == SLIM_TOKEN_DOM712A_INCR                           ){ret_val= 0x1E02;}
    else if(in_info == SLIM_TOKEN_DOM712A_DECR                           ){ret_val= 0x1E03;}
    else if(in_info == SLIM_TOKEN_DOM712A_INVERT                         ){ret_val= 0x150A;}
    else if(in_info == SLIM_TOKEN_DOM712A_INCR_WRAP                      ){ret_val= 0x8507;}
    else if(in_info == SLIM_TOKEN_DOM712A_DECR_WRAP                      ){ret_val= 0x8508;}
    else if(in_info == SLIM_TOKEN_DOM712A_VENDOR                         ){ret_val= 0x1F00;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERER                       ){ret_val= 0x1F01;}
    else if(in_info == SLIM_TOKEN_DOM712A_VERSION                        ){ret_val= 0x1F02;}
    else if(in_info == SLIM_TOKEN_DOM712A_NEAREST                        ){ret_val= 0x2600;}
    else if(in_info == SLIM_TOKEN_DOM712A_LINEAR                         ){ret_val= 0x2601;}
    else if(in_info == SLIM_TOKEN_DOM712A_NEAREST_MIPMAP_NEAREST         ){ret_val= 0x2700;}
    else if(in_info == SLIM_TOKEN_DOM712A_LINEAR_MIPMAP_NEAREST          ){ret_val= 0x2701;}
    else if(in_info == SLIM_TOKEN_DOM712A_NEAREST_MIPMAP_LINEAR          ){ret_val= 0x2702;}
    else if(in_info == SLIM_TOKEN_DOM712A_LINEAR_MIPMAP_LINEAR           ){ret_val= 0x2703;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_MAG_FILTER             ){ret_val= 0x2800;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_MIN_FILTER             ){ret_val= 0x2801;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_WRAP_S                 ){ret_val= 0x2802;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_WRAP_T                 ){ret_val= 0x2803;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE                        ){ret_val= 0x1702;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_CUBE_MAP               ){ret_val= 0x8513;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_BINDING_CUBE_MAP       ){ret_val= 0x8514;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_CUBE_MAP_POSITIVE_X    ){ret_val= 0x8515;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_CUBE_MAP_NEGATIVE_X    ){ret_val= 0x8516;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_CUBE_MAP_POSITIVE_Y    ){ret_val= 0x8517;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_CUBE_MAP_NEGATIVE_Y    ){ret_val= 0x8518;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_CUBE_MAP_POSITIVE_Z    ){ret_val= 0x8519;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE_CUBE_MAP_NEGATIVE_Z    ){ret_val= 0x851A;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_CUBE_MAP_TEXTURE_SIZE      ){ret_val= 0x851C;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE0                       ){ret_val= 0x84C0;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE1                       ){ret_val= 0x84C1;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE2                       ){ret_val= 0x84C2;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE3                       ){ret_val= 0x84C3;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE4                       ){ret_val= 0x84C4;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE5                       ){ret_val= 0x84C5;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE6                       ){ret_val= 0x84C6;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE7                       ){ret_val= 0x84C7;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE8                       ){ret_val= 0x84C8;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE9                       ){ret_val= 0x84C9;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE10                      ){ret_val= 0x84CA;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE11                      ){ret_val= 0x84CB;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE12                      ){ret_val= 0x84CC;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE13                      ){ret_val= 0x84CD;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE14                      ){ret_val= 0x84CE;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE15                      ){ret_val= 0x84CF;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE16                      ){ret_val= 0x84D0;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE17                      ){ret_val= 0x84D1;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE18                      ){ret_val= 0x84D2;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE19                      ){ret_val= 0x84D3;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE20                      ){ret_val= 0x84D4;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE21                      ){ret_val= 0x84D5;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE22                      ){ret_val= 0x84D6;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE23                      ){ret_val= 0x84D7;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE24                      ){ret_val= 0x84D8;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE25                      ){ret_val= 0x84D9;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE26                      ){ret_val= 0x84DA;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE27                      ){ret_val= 0x84DB;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE28                      ){ret_val= 0x84DC;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE29                      ){ret_val= 0x84DD;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE30                      ){ret_val= 0x84DE;}
    else if(in_info == SLIM_TOKEN_DOM712A_TEXTURE31                      ){ret_val= 0x84DF;}
    else if(in_info == SLIM_TOKEN_DOM712A_ACTIVE_TEXTURE                 ){ret_val= 0x84E0;}
    else if(in_info == SLIM_TOKEN_DOM712A_REPEAT                         ){ret_val= 0x2901;}
    else if(in_info == SLIM_TOKEN_DOM712A_CLAMP_TO_EDGE                  ){ret_val= 0x812F;}
    else if(in_info == SLIM_TOKEN_DOM712A_MIRRORED_REPEAT                ){ret_val= 0x8370;}
    else if(in_info == SLIM_TOKEN_DOM712A_FLOAT_VEC2                     ){ret_val= 0x8B50;}
    else if(in_info == SLIM_TOKEN_DOM712A_FLOAT_VEC3                     ){ret_val= 0x8B51;}
    else if(in_info == SLIM_TOKEN_DOM712A_FLOAT_VEC4                     ){ret_val= 0x8B52;}
    else if(in_info == SLIM_TOKEN_DOM712A_INT_VEC2                       ){ret_val= 0x8B53;}
    else if(in_info == SLIM_TOKEN_DOM712A_INT_VEC3                       ){ret_val= 0x8B54;}
    else if(in_info == SLIM_TOKEN_DOM712A_INT_VEC4                       ){ret_val= 0x8B55;}
    else if(in_info == SLIM_TOKEN_DOM712A_BOOL                           ){ret_val= 0x8B56;}
    else if(in_info == SLIM_TOKEN_DOM712A_BOOL_VEC2                      ){ret_val= 0x8B57;}
    else if(in_info == SLIM_TOKEN_DOM712A_BOOL_VEC3                      ){ret_val= 0x8B58;}
    else if(in_info == SLIM_TOKEN_DOM712A_BOOL_VEC4                      ){ret_val= 0x8B59;}
    else if(in_info == SLIM_TOKEN_DOM712A_FLOAT_MAT2                     ){ret_val= 0x8B5A;}
    else if(in_info == SLIM_TOKEN_DOM712A_FLOAT_MAT3                     ){ret_val= 0x8B5B;}
    else if(in_info == SLIM_TOKEN_DOM712A_FLOAT_MAT4                     ){ret_val= 0x8B5C;}
    else if(in_info == SLIM_TOKEN_DOM712A_SAMPLER_2D                     ){ret_val= 0x8B5E;}
    else if(in_info == SLIM_TOKEN_DOM712A_SAMPLER_CUBE                   ){ret_val= 0x8B60;}
    else if(in_info == SLIM_TOKEN_DOM712A_VERTEX_ATTRIB_ARRAY_ENABLED    ){ret_val= 0x8622;}
    else if(in_info == SLIM_TOKEN_DOM712A_VERTEX_ATTRIB_ARRAY_SIZE       ){ret_val= 0x8623;}
    else if(in_info == SLIM_TOKEN_DOM712A_VERTEX_ATTRIB_ARRAY_STRIDE     ){ret_val= 0x8624;}
    else if(in_info == SLIM_TOKEN_DOM712A_VERTEX_ATTRIB_ARRAY_TYPE       ){ret_val= 0x8625;}
    else if(in_info == SLIM_TOKEN_DOM712A_VERTEX_ATTRIB_ARRAY_NORMALIZED ){ret_val= 0x886A;}
    else if(in_info == SLIM_TOKEN_DOM712A_VERTEX_ATTRIB_ARRAY_POINTER    ){ret_val= 0x8645;}
    else if(in_info == SLIM_TOKEN_DOM712A_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING){ret_val= 0x889F;}
    else if(in_info == SLIM_TOKEN_DOM712A_COMPILE_STATUS                 ){ret_val= 0x8B81;}
/*    else if(in_info == SLIM_TOKEN_DOM712A_INFO_LOG_LENGTH                ){ret_val= 0x8B84;}*/
/*    else if(in_info == SLIM_TOKEN_DOM712A_SHADER_SOURCE_LENGTH           ){ret_val= 0x8B88;}*/
    else if(in_info == SLIM_TOKEN_DOM712A_LOW_FLOAT                      ){ret_val= 0x8DF0;}
    else if(in_info == SLIM_TOKEN_DOM712A_MEDIUM_FLOAT                   ){ret_val= 0x8DF1;}
    else if(in_info == SLIM_TOKEN_DOM712A_HIGH_FLOAT                     ){ret_val= 0x8DF2;}
    else if(in_info == SLIM_TOKEN_DOM712A_LOW_INT                        ){ret_val= 0x8DF3;}
    else if(in_info == SLIM_TOKEN_DOM712A_MEDIUM_INT                     ){ret_val= 0x8DF4;}
    else if(in_info == SLIM_TOKEN_DOM712A_HIGH_INT                       ){ret_val= 0x8DF5;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER                    ){ret_val= 0x8D40;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER                   ){ret_val= 0x8D41;}
    else if(in_info == SLIM_TOKEN_DOM712A_RGBA4                          ){ret_val= 0x8056;}
    else if(in_info == SLIM_TOKEN_DOM712A_RGB5_A1                        ){ret_val= 0x8057;}
    else if(in_info == SLIM_TOKEN_DOM712A_RGB565                         ){ret_val= 0x8D62;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_COMPONENT16              ){ret_val= 0x81A5;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_INDEX                  ){ret_val= 0x1901;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_INDEX8                 ){ret_val= 0x8D48;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_STENCIL                  ){ret_val= 0x84F9;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER_WIDTH             ){ret_val= 0x8D42;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER_HEIGHT            ){ret_val= 0x8D43;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER_INTERNAL_FORMAT   ){ret_val= 0x8D44;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER_RED_SIZE          ){ret_val= 0x8D50;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER_GREEN_SIZE        ){ret_val= 0x8D51;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER_BLUE_SIZE         ){ret_val= 0x8D52;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER_ALPHA_SIZE        ){ret_val= 0x8D53;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER_DEPTH_SIZE        ){ret_val= 0x8D54;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER_STENCIL_SIZE      ){ret_val= 0x8D55;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE           ){ret_val= 0x8CD0;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME           ){ret_val= 0x8CD1;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL         ){ret_val= 0x8CD2;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE ){ret_val= 0x8CD3;}
    else if(in_info == SLIM_TOKEN_DOM712A_COLOR_ATTACHMENT0              ){ret_val= 0x8CE0;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_ATTACHMENT               ){ret_val= 0x8D00;}
    else if(in_info == SLIM_TOKEN_DOM712A_STENCIL_ATTACHMENT             ){ret_val= 0x8D20;}
    else if(in_info == SLIM_TOKEN_DOM712A_DEPTH_STENCIL_ATTACHMENT       ){ret_val= 0x821A;}
    else if(in_info == SLIM_TOKEN_DOM712A_NONE                           ){ret_val= 0;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER_COMPLETE           ){ret_val= 0x8CD5;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER_INCOMPLETE_ATTACHMENT ){ret_val= 0x8CD6;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT ){ret_val= 0x8CD7;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER_INCOMPLETE_DIMENSIONS         ){ret_val= 0x8CD9;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER_UNSUPPORTED                   ){ret_val= 0x8CDD;}
    else if(in_info == SLIM_TOKEN_DOM712A_FRAMEBUFFER_BINDING          ){ret_val= 0x8CA6;}
    else if(in_info == SLIM_TOKEN_DOM712A_RENDERBUFFER_BINDING         ){ret_val= 0x8CA7;}
    else if(in_info == SLIM_TOKEN_DOM712A_MAX_RENDERBUFFER_SIZE        ){ret_val= 0x84E8;}
    else if(in_info == SLIM_TOKEN_DOM712A_INVALID_FRAMEBUFFER_OPERATION){ret_val= 0x0506;}
    else if(in_info == SLIM_TOKEN_DOM712A_UNPACK_FLIP_Y_WEBGL          ){ret_val= 0x9240;}
    else if(in_info == SLIM_TOKEN_DOM712A_UNPACK_PREMULTIPLY_ALPHA_WEBGL){ret_val= 0x9241;}
    else if(in_info == SLIM_TOKEN_DOM712A_CONTEXT_LOST_WEBGL            ){ret_val= 0x9242;}
    else if(in_info == SLIM_TOKEN_DOM712A_UNPACK_COLORSPACE_CONVERSION_WEBGL){ret_val= 0x9243;}
    else if(in_info == SLIM_TOKEN_DOM712A_BROWSER_DEFAULT_WEBGL          ){ret_val= 0x9244;}
	else{
		ret_val=0;
		}
	return TDOMValue_SetInt(in_engine, out_val, ret_val);

	}
	engine_class=TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
    SLIM_ASSERT(in_get);
	if(in_info == SLIM_TOKEN_DOM712A_length)
	{

		if (!DOMBind_IsInherit(bind_class, SLIM_DOM712_IF_ArrayBufferView, in_objiftype)) 
		{
			SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
			return slim_false;
		}
		if(in_objiftype!=SLIM_DOM712_IF_ArrayBufferView)
		{
			info=(WebGLArrayInfo*)TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
			return TDOMValue_SetInt(in_engine, out_val, info->fcount);
		}	
	}
	else if(in_info == SLIM_TOKEN_DOM712A_byteLength)
	{
		if(in_objiftype==SLIM_DOM712_IF_ArrayBuffer)
		{
			info=(WebGLArrayInfo*)TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
			return TDOMValue_SetInt(in_engine, out_val, info->fbyteLength);
		}
		if (!DOMBind_IsInherit(bind_class, SLIM_DOM712_IF_ArrayBufferView, in_objiftype)) 
		{
			SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
			return slim_false;
		}
		info=(WebGLArrayInfo*)TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		return TDOMValue_SetInt(in_engine, out_val, info->fbyteLength);
	}
	else if(in_info == SLIM_TOKEN_DOM712A_byteOffset)
	{
		if (!DOMBind_IsInherit(bind_class, SLIM_DOM712_IF_ArrayBufferView, in_objiftype)) 
		{
			SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
			return slim_false;
		}
		info=(WebGLArrayInfo*)TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		return TDOMValue_SetInt(in_engine, out_val, info->fbyteOffset);
	}
	else if(in_info == SLIM_TOKEN_DOM712A_type)
	{
		if(in_objiftype==SLIM_DOM712_IF_WebGLActiveInfo)
		{
			
			slim_handle hWebGLActiveInfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
			TWEBGLActiveInfo* iWebGLActiveInfo =(TWEBGLActiveInfo*)slim_handle_lock(hWebGLActiveInfo);
			slim_int type=iWebGLActiveInfo->ftype;
			slim_handle_unlock(hWebGLActiveInfo);
			
			return TDOMValue_SetInt(in_engine, out_val, type);
		}
	}
	else if(in_info == SLIM_TOKEN_DOM712A_BYTES_PER_ELEMENT)
	{
		if(in_objiftype==SLIM_DOM712_IF_Int8Array || in_objiftype==SLIM_DOM712_IF_Uint8Array)
		{
			return TDOMValue_SetInt(in_engine, out_val, 1);
		}
		else if(in_objiftype==SLIM_DOM712_IF_Int16Array || in_objiftype==SLIM_DOM712_IF_Uint16Array)
		{
			return TDOMValue_SetInt(in_engine, out_val, 2);
		}
		if(in_objiftype==SLIM_DOM712_IF_Int32Array || in_objiftype==SLIM_DOM712_IF_Uint32Array || in_objiftype==SLIM_DOM712_IF_Float32Array)
		{
			return TDOMValue_SetInt(in_engine, out_val, 4);
		}
		if(in_objiftype==SLIM_DOM712_IF_Float64Array)
		{
			return TDOMValue_SetInt(in_engine, out_val, 8);
		}
	}


    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}


slim_bool
DOM712_RWAttr_boolean(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM712AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;

    SLIM_ENTER(DOM712_RWAttr_boolean);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM712_RWAttr_boolean"));
    /* 
        Read & Write attribute
        WebGLContextAttributes   ::alpha, antialias, depth, premultipliedAlpha, stencil
    */

	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID=slim_handle_lock(hWebGLInstanceID);
	if(in_info == SLIM_TOKEN_DOM712A_premultipliedAlpha)
	{
		TDOMValue_SetBool(out_val,(slim_bool) webglGetContextAttrPremultipledAlphaPeer(iWebGLInstanceID));
		slim_handle_unlock(hWebGLInstanceID);
		return slim_true;
	}
	else if (in_info==SLIM_TOKEN_DOM712A_preserveDrawingBuffer)
	{
		TDOMValue_SetBool(out_val, (slim_bool) webglGetContextAttrPreserveDrawingBufferPeer(iWebGLInstanceID));
		slim_handle_unlock(hWebGLInstanceID);
		return slim_true;
	}
	else if (in_info==SLIM_TOKEN_DOM712A_alpha)
	{
		TDOMValue_SetBool(out_val, (slim_bool) webglGetContextAttrAlphaPeer(iWebGLInstanceID));
		slim_handle_unlock(hWebGLInstanceID);
		return slim_true;
	}
	else if (in_info==SLIM_TOKEN_DOM712A_depth)
	{
		TDOMValue_SetBool(out_val, (slim_bool) webglGetContextAttrDepthPeer(iWebGLInstanceID));
		slim_handle_unlock(hWebGLInstanceID);
		return slim_true;
	}
	else if (in_info==SLIM_TOKEN_DOM712A_stencil)
	{
		TDOMValue_SetBool(out_val, (slim_bool) webglGetContextAttrStencilPeer(iWebGLInstanceID));
		slim_handle_unlock(hWebGLInstanceID);
		return slim_true;
	}
	else if (in_info==SLIM_TOKEN_DOM712A_antialias)
	{
		TDOMValue_SetBool(out_val, (slim_bool) webglGetContextAttrAntialiasPeer(iWebGLInstanceID));
		slim_handle_unlock(hWebGLInstanceID);
		return slim_true;
	}
	slim_handle_unlock(hWebGLInstanceID);
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}

static TDOMAttrInfo*
DOM712AttrInfo_FindEnum(TDOMModuleEntry *in_entry, sii_wchar *in_s, slim_int in_len, TDOMAttrProc *out_proc, jsFOwnPropertyRef_vtbl **out_vtbl, sii_uc_split_ss *out_name)
{
	TDOM712AttrInfo *info;

	if (in_s == slim_nil) {
		if (in_len < SLIM_TOKEN_DOM712A_TOKENS)
			info = (TDOM712AttrInfo *)&cSlim_Token_DOM712A[in_len];
		else
			info = slim_nil;
	} else {
		info = DOM712AttrInfo_CaseFindSS(in_s, in_len);
	}
	
	if (info) {
		if (out_proc) {
			*out_proc = in_entry->fAttrProcTable[info->fBase.fID];
		}
		if (out_vtbl) {
			*out_vtbl = slim_nil;
		}
		if (out_name) {
			SII_UC_SPLIT_SS_SET(*out_name, DOM712AttrInfo_GetItemName(info->fBase.fID),
				DOM712AttrInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMAttrInfo *)info;
}

static TDOMMethodInfo*
DOM712MethodInfo_FindEnum(TDOMModuleEntry *in_entry, sii_wchar *in_s, slim_int in_len, TDOMMethodProcInfo **out_proc, sii_uc_split_ss *out_name)
{
	TDOM712MethodInfo *info;
	
	if (in_s == slim_nil) {
		if (in_len < SLIM_TOKEN_DOM712M_TOKENS)
			info = (TDOM712MethodInfo *)&cSlim_Token_DOM712M[in_len];
		else
			info = slim_nil;
	} else {
		info = DOM712MethodInfo_CaseFindSS(in_s, in_len);
	}
	if (info) {
		if (out_proc) {
			*out_proc = &in_entry->fMethodProcTable[info->fBase.fID];
		}
		if (out_name) {
			SII_UC_SPLIT_SS_SET(*out_name, DOM712MethodInfo_GetItemName(info->fBase.fID),
				DOM712MethodInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMMethodInfo *)info;
}

void
DOM712_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque)
{
	/* check this object is DOM object or not */
	TScriptEngineClass *engine_class;
	TDOMMethodInfo *method_info = (TDOMMethodInfo*)(in_opaque);
	engine_class = TScriptEngine_Class(self);
	
	SLIM_ASSERT(TDOMObj_IsDOMObj(engine_class, in_obj));
#ifdef SLIM_CONFIG_LOOM_DEBUG
	{
		slim_int iftype, module;
		iftype = TDOMObj_GetInterface(engine_class, in_obj);
		module = DOMIF_GetModuleNum(iftype);
		SLIM_ASSERT(module == 4);
	}
#endif
	if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, &method_info->fBase, SLIM_DOM_SOP_TYPE_METHOD)) {
		TScriptEngine_ThrowSOPSecurityException(self);
		return;
	}
}

void
TDOMModuleEntry_DOM712_Init(TDOMModuleEntry *self)
{
	self->fMethodFind = DOM712MethodInfo_FindEnum;
	self->fAttrFind = DOM712AttrInfo_FindEnum;
	self->fPreCheck = DOM712_MethodPreCheck;
	self->fCheckIF = TDOM712MethodAttrInfo_CheckIF;
	self->fInfo = (TDOMIFInfo *)gSlim_DOM712IFInfo;
	self->fHasInterfaceObject = TDOMModuleEntry_HasDOM712InterfaceObject;
	self->fItemSize = sizeof(gSlim_DOM712IFInfo[0]);
	
	TDOMModuleEntry_SetDOM712IFNameTable(self);
	TDOMModuleEntry_SetDOM712MethodProcTable(self);
	TDOMModuleEntry_SetDOM712AttrProcTable(self);
    TDOMModuleEntry_SetDOM712ClassTable(self);
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */
#endif

