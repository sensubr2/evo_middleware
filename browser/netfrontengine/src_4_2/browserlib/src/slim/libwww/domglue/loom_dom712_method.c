/*
        loom_dom712_method.c
        Copyright(c) 1996-2011 ACCESS CO., LTD.
        All rights are reserved by ACCESS CO., LTD., whether the whole or
        part of the source code including any modifications.
 */

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/dombind.h>
#include <slim/private/www/loom_dom_typedarrays.h>
#include <slim/private/www/canvas.h>

#ifdef SLIM_CONFIG_USE_WEBGL
#include <slim/webgl/webgl_peer.h>
#include <slim/webgl/webgl_instance_peer.h>
#include <GLES2/gl2.h>
#ifndef GLchar
typedef char GLchar;
#endif

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

static slim_bool isWebGLArray(slim_int in_iftype)
{
	switch(in_iftype)
	{
	case SLIM_DOM712_IF_Int8Array:
	case SLIM_DOM712_IF_Uint8Array:
	case SLIM_DOM712_IF_Int16Array:
	case SLIM_DOM712_IF_Uint16Array:
	case SLIM_DOM712_IF_Int32Array:
	case SLIM_DOM712_IF_Uint32Array:
	case SLIM_DOM712_IF_Float32Array:
		return slim_true;
	default:
		return slim_false;
	}
}
static void webGLsetError(TWEBGLinstanceID* in_instanceID, slim_int error)
{
	in_instanceID->invalidOp=error;
}

static void unlockWebGLTexture(slim_handle in_texture)
{
	TWEBGLTexture* iwebGLTexture=(TWEBGLTexture*)slim_handle_lock(in_texture);
	iwebGLTexture->fuseCount-=1;
	if(iwebGLTexture->ftoRemove && iwebGLTexture->fuseCount==0)
	{
		glDeleteTextures(1,&iwebGLTexture->ftexture);
		iwebGLTexture->ftoRemove=slim_false;
		iwebGLTexture->fremoved=slim_true;
	}
	slim_handle_unlock(in_texture);
}

static slim_bool lockWebGLTexture(slim_handle in_texture)
{
	TWEBGLTexture* iwebGLTexture=(TWEBGLTexture*)slim_handle_lock(in_texture);
	
	if(iwebGLTexture->ftoRemove || iwebGLTexture->fremoved)
	{
		slim_handle_unlock(in_texture);
		return slim_false;
	}
	else
	{
		iwebGLTexture->fuseCount+=1;
		slim_handle_unlock(in_texture);
		return slim_true;
	}
}

void
DOMUtil_WebGLObj_Destructor(TDOMBindWebGLObjEntry *self, TDOMBind *in_bind)
{
	slim_handle hinfo;
	TDOMObj_ResetClass(in_bind->fScriptEngineClass, self->fBase.fObj, slim_false);
	hinfo=(slim_handle)self->fUserData;
	if(hinfo && self->fownMemory)
	{
		switch(self->fifType)
		{
			case SLIM_DOM712_IF_WebGLShader:
			case SLIM_DOM712_IF_WebGLTexture:
			case SLIM_DOM712_IF_WebGLBuffer:
			case SLIM_DOM712_IF_WebGLFramebuffer:
			case SLIM_DOM712_IF_WebGLRenderbuffer:
				break;
			case SLIM_DOM712_IF_WebGLProgram:
				{
					TWEBGLProgram* iprogram=(TWEBGLProgram*)slim_handle_lock(hinfo);
					if(iprogram->fAScount)
					{
						slim_handle_free(iprogram->fASList);
						iprogram->fAScount=0;
					}
					if(iprogram->fAAcount){
						slim_handle_free(iprogram->fAAList);
						iprogram->fAAcount=0;
					}
					if(iprogram->fprogram)
					{
						glDeleteProgram(iprogram->fprogram);
						iprogram->fprogram=0;
					}
					slim_handle_unlock(hinfo);
				}
				break;
			case SLIM_DOM712_IF_WebGLRenderingContext:
				{
					TWEBGLinstanceID* instance=slim_handle_lock(hinfo);
					if(instance->fbindedTexture2D)
					{
						slim_handle_free(instance->fbindedTexture2D);
						instance->fbindedTexture2D=slim_nil;
					}
					if(instance->fbindedTextureCM)
					{
						slim_handle_free(instance->fbindedTextureCM);
						instance->fbindedTextureCM=slim_nil;
					}
					if(instance->fvertexBufferPointer)
					{
						slim_handle_free(instance->fvertexBufferPointer);
						instance->fvertexBufferPointer=slim_nil;
					}
				}
				break;
			case SLIM_DOM712_IF_WebGLActiveInfo:
				{
					TWEBGLActiveInfo* iWebGLActiveInfo=(TWEBGLActiveInfo*)slim_handle_lock(hinfo);
					if(iWebGLActiveInfo->fname)
						TDOMString_Delete(iWebGLActiveInfo->fname);
					slim_handle_unlock(hinfo);
					break;
				}
			case SLIM_DOM712_IF_WebGLUniformLocation:
			case SLIM_DOM712_IF_WebGLContextAttributes:
			case SLIM_DOM712_IF_WebGLContextEvent:
				break;
			default:
				return;
		}
		slim_handle_free(hinfo);
	}
}

static slim_int GetShaderValue(TScriptEngine in_engine,slim_int in_stringPos, slim_int in_objPos, TDOMArgs* in_argv,slim_int* out_shader,slim_handle* out_handle,slim_handle* out_parent,slim_int * out_type)
{
	TDOMObj element_obj;
	TDOMString name;
	slim_int tmp;
	slim_int err;

	name=TDOMArgs_ToString(in_engine,in_argv,in_stringPos);
	if (!name) {
		return SLIM_E_EXCEPTION;
	}
	if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
	{
		tmp=1;
	}
	else 
	{
		tmp=0;
	}
	TDOMString_Unlock(name);
	/*Get buffer value: */
	err = TDOMArgs_GetDOMObjAfterToString(in_argv, in_stringPos,in_objPos, &element_obj);
	if (err != SLIM_E_OK || !element_obj || tmp) {
		if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
		{
			if(tmp==0)
			{
				*out_shader=0;
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_NOTSUPPORTED;

			}
			else
			{
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_EXCEPTION;
			}
		}
		else
		{
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return SLIM_E_EXCEPTION;
		}
	}
	else
	{
		slim_int iftype;
		TWEBGLShader* ishader;
		slim_handle hshader;
		TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
		/*Get Program value: */
		TDOMString_Delete(name);
        iftype = TDOMObj_GetInterface(engine_class, element_obj);

        if (SLIM_DOM712_IF_WebGLShader!= iftype) {
			return SLIM_E_EXCEPTION;
		}
		hshader= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
		ishader=(TWEBGLShader*)slim_handle_lock(hshader);
		*out_shader=ishader->fshader;
		*out_parent=ishader->fParent;
		if(out_type)
			*out_type=ishader->ftype;
		if(out_handle)
			*out_handle=hshader;
		slim_handle_unlock(hshader);
		return SLIM_E_OK;
	}
	return SLIM_E_EXCEPTION;
}

static slim_int GetTextureValue(TScriptEngine in_engine,slim_int in_stringPos, slim_int in_objPos, TDOMArgs* in_argv,GLuint* out_texture,slim_handle * out_handle,slim_handle* out_parent)
{
	TDOMObj element_obj;
	TDOMString name;
	slim_int tmp;
	slim_int err;
	TWEBGLTexture *iWebGLTexture;
	slim_handle hWebGLTexture;

	name=TDOMArgs_ToString(in_engine,in_argv,in_stringPos);
	if (!name) {
		return slim_false;
	}
	if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
	{
		tmp=1;
	}
	else 
	{
		tmp=0;
	}
	TDOMString_Unlock(name);
	/*Get buffer value: */
	err = TDOMArgs_GetDOMObjAfterToString(in_argv, in_stringPos,in_objPos, &element_obj);
	if (err != SLIM_E_OK || !element_obj || tmp) {
		if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
		{
			if(tmp==0)
			{
				if(out_handle)
					*out_handle=0;
				*out_texture=0;
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_NOTSUPPORTED;

			}
			else
			{
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_EXCEPTION;
			}
		}
		else
		{
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return SLIM_E_EXCEPTION;
		}
	}
	else
	{
		slim_int iftype;
		TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
		/*Get Program value: */
        
		iftype = TDOMObj_GetInterface(engine_class, element_obj);
		TDOMString_Delete(name);
        if (SLIM_DOM712_IF_WebGLTexture!= iftype) {
			return SLIM_E_EXCEPTION;
		}
		hWebGLTexture=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
		iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);
		*out_texture=iWebGLTexture->ftexture;
		*out_parent=iWebGLTexture->fparent;
		slim_handle_unlock(hWebGLTexture);
		if(out_handle)
			*out_handle=hWebGLTexture;
		return SLIM_E_OK;
	}
	return SLIM_E_EXCEPTION;
}


static slim_int GetFramebufferValue(TScriptEngine in_engine,slim_int in_stringPos, slim_int in_objPos, TDOMArgs* in_argv,GLuint* out_bufferId,slim_int* out_depth,slim_int* out_depthStencil,slim_int * out_stencil,slim_handle *out_handle,slim_handle* out_parent)
{
	TDOMObj element_obj;
	TDOMString name;
	slim_int tmp;
	slim_int err;
	slim_handle hWebGLFrmInstance;
	TWEBGLFrmBuffInstance* iWebGLFrmInstance;

	name=TDOMArgs_ToString(in_engine,in_argv,in_stringPos);
	if (!name) {
		return SLIM_E_EXCEPTION;
	}
	if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
	{
		tmp=1;
	}
	else 
	{
		tmp=0;
	}
	TDOMString_Unlock(name);
	/*Get buffer value: */
	err = TDOMArgs_GetDOMObjAfterToString(in_argv, in_stringPos,in_objPos, &element_obj);
	if (err != SLIM_E_OK || !element_obj || tmp) {
		if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
		{
			if(tmp==0)
			{
				*out_bufferId=0;
				if(out_depth)
					*out_depth=0;
				if(out_depthStencil)
					*out_depthStencil=0;
				if(out_stencil)
					*out_stencil=0;
				if(out_handle)
					*out_handle=0;
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_NOTSUPPORTED;

			}
			else
			{
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_EXCEPTION;
			}
		}
		else
		{
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return SLIM_E_EXCEPTION;
		}
	}
	else
	{
		slim_int iftype;
		TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
		/*Get Program value: */
		iftype = TDOMObj_GetInterface(engine_class, element_obj);

		TDOMString_Delete(name);
        if (SLIM_DOM712_IF_WebGLFramebuffer!= iftype) {
			return SLIM_E_EXCEPTION;
		}
		hWebGLFrmInstance= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
		iWebGLFrmInstance=(TWEBGLFrmBuffInstance*)slim_handle_lock(hWebGLFrmInstance);
		*out_bufferId=iWebGLFrmInstance->fbufferid;
		if(out_depth)
			*out_depth=iWebGLFrmInstance->fdepthAtt;
		if(out_depthStencil)
			*out_depthStencil=iWebGLFrmInstance->fdepthStencilAtt;
		if(out_stencil)
			*out_stencil=iWebGLFrmInstance->fstencilAtt;
		if(out_handle)
			*out_handle=hWebGLFrmInstance;
		*out_parent=iWebGLFrmInstance->fparent;
		slim_handle_unlock(hWebGLFrmInstance);
		return SLIM_E_OK;
	}
	return SLIM_E_EXCEPTION;
}
static slim_int GetProgramValue(TScriptEngine in_engine,slim_int in_stringPos, slim_int in_objPos, TDOMArgs* in_argv,slim_handle* out_programHandle)
{
	TDOMObj element_obj;
	TDOMString name;
	slim_int tmp;
	slim_int err;

	name=TDOMArgs_ToString(in_engine,in_argv,in_stringPos);
	if (!name) {
		return SLIM_E_EXCEPTION;
	}
	if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
	{
		tmp=1;
	}
	else 
	{
		tmp=0;
	}
	TDOMString_Unlock(name);
	/*Get buffer value: */
	err = TDOMArgs_GetDOMObjAfterToString(in_argv, in_stringPos,in_objPos, &element_obj);
	if (err != SLIM_E_OK || !element_obj || tmp) {
		if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
		{
			if(tmp==0)
			{
				*out_programHandle=0;
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_NOTSUPPORTED;

			}
			else
			{
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_EXCEPTION;
			}
		}
		else
		{
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return SLIM_E_EXCEPTION;
		}
	}
	else
	{
		slim_int iftype;
		TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
		/*Get Program value: */
		TDOMString_Delete(name);
		iftype = TDOMObj_GetInterface(engine_class, element_obj);

        if (SLIM_DOM712_IF_WebGLProgram!= iftype) {
			return SLIM_E_EXCEPTION;
		}
		*out_programHandle=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
		return SLIM_E_OK;
	}
	return SLIM_E_EXCEPTION;
}

static slim_int GetBufferValue(TScriptEngine in_engine,slim_int in_stringPos, slim_int in_objPos, TDOMArgs* in_argv,slim_int* out_bufferId,slim_int* out_bindType,slim_int in_target,slim_handle *out_handle,slim_handle * out_parent)
{
	TDOMObj element_obj;
	TDOMString name;
	slim_int tmp;
	slim_int err;

	name=TDOMArgs_ToString(in_engine,in_argv,in_stringPos);
	if (!name) {
		return SLIM_E_EXCEPTION;
	}
	if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
	{
		tmp=1;
	}
	else 
	{
		tmp=0;
	}
	TDOMString_Unlock(name);
	/*Get buffer value: */
	err = TDOMArgs_GetDOMObjAfterToString(in_argv, in_stringPos,in_objPos, &element_obj);
	if (err != SLIM_E_OK || !element_obj || tmp) {
		if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
		{
			if(tmp==0)
			{
				*out_bufferId=0;
				if(out_bindType)
					*out_bindType=0;
				if(out_handle)
					*out_handle=0;
				if(out_parent)
					*out_parent=0;
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_NOTSUPPORTED;
				
			}
			else
			{
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_EXCEPTION;
			}
		}
		else
		{
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return SLIM_E_EXCEPTION;
		}
	}
	else
	{
		slim_handle hWebGLBufferInstance;
		TWEBGLBufferInstance* iWebGLBufferInstance;
		slim_int iftype;
		TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
		/*Get Program value: */
		iftype = TDOMObj_GetInterface(engine_class, element_obj);

		TDOMString_Delete(name);
        if (SLIM_DOM712_IF_WebGLBuffer!= iftype) {
			return SLIM_E_EXCEPTION;
		}
		hWebGLBufferInstance= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
		iWebGLBufferInstance=(TWEBGLBufferInstance*)slim_handle_lock(hWebGLBufferInstance);
		*out_bufferId=iWebGLBufferInstance->fbufferid;
		if(out_bindType)
			*out_bindType=iWebGLBufferInstance->fbindType;
		if(out_handle)
			*out_handle=hWebGLBufferInstance;
		if(out_parent)
					*out_parent=iWebGLBufferInstance->fparent;
		if(in_target)
		{
			if(iWebGLBufferInstance->fbindType == in_target || iWebGLBufferInstance->fbindType==0)
			{
				iWebGLBufferInstance->fbindType=in_target;
			}
		}
		slim_handle_unlock(hWebGLBufferInstance);
		return SLIM_E_OK;
	}
	return SLIM_E_EXCEPTION;
}

static slim_int GetRenderBufferValue(TScriptEngine in_engine,slim_int in_stringPos, slim_int in_objPos, TDOMArgs* in_argv,GLuint* out_bufferId,slim_int* out_attachment,slim_int* out_internalFormat,slim_handle * out_renderHandle,slim_handle *out_parent)
{
	TDOMObj element_obj;
	TDOMString name;
	slim_int tmp;
	slim_int err;
	slim_handle hWebGLRenderInstance;
	TWEBGLRnrBuffInstance* iWebGLRenderInstance;

	name=TDOMArgs_ToString(in_engine,in_argv,in_stringPos);
	if (!name) {
		return SLIM_E_EXCEPTION;
	}
	if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
	{
		tmp=1;
	}
	else
	{
		tmp=0;
	}
	TDOMString_Unlock(name);
	/*Get buffer value: */
	err = TDOMArgs_GetDOMObjAfterToString(in_argv, in_stringPos,in_objPos, &element_obj);
	if (err != SLIM_E_OK || !element_obj || tmp) {
		if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
		{
			if(tmp==0)
			{
				*out_bufferId=0;
				if(out_attachment)
					*out_attachment=0;
				if(out_internalFormat)
					*out_internalFormat=0;
				if(out_renderHandle)
					*out_renderHandle=0;
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_NOTSUPPORTED;

			}
			else
			{
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_EXCEPTION;
			}
		}
		else
		{
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return SLIM_E_EXCEPTION;
		}
	}
	else
	{
		slim_int iftype;
		TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
		/*Get Program value: */
        iftype = TDOMObj_GetInterface(engine_class, element_obj);

		TDOMString_Delete(name);
        if (SLIM_DOM712_IF_WebGLRenderbuffer!= iftype) {
			return SLIM_E_EXCEPTION;
		}
		hWebGLRenderInstance= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
		iWebGLRenderInstance=(TWEBGLRnrBuffInstance*)slim_handle_lock(hWebGLRenderInstance);
		*out_bufferId=iWebGLRenderInstance->fbufferid;
		if(out_attachment)
			*out_attachment=iWebGLRenderInstance->fattachment;
		if(out_internalFormat)
			*out_internalFormat=iWebGLRenderInstance->finternalFormat;
		if(out_renderHandle)
			*out_renderHandle=hWebGLRenderInstance;
		*out_parent=iWebGLRenderInstance->fparent;
		slim_handle_unlock(hWebGLRenderInstance);
		return SLIM_E_OK;
	}
	return SLIM_E_EXCEPTION;
}
static slim_bool GetLocationValue(TScriptEngine in_engine,slim_int in_stringPos, slim_int in_objPos, TDOMArgs* in_argv,slim_int* out_linkId,slim_int * out_arraySize,slim_int * out_offset,slim_handle * out_program,slim_int * out_type, slim_int* out_location,slim_int * out_size)
{
	TDOMObj element_obj;
	TDOMString name;
	slim_int tmp;
	slim_int err;
	TWEBGLUniform* iUniform;
	slim_handle hUniform;

	name=TDOMArgs_ToString(in_engine,in_argv,in_stringPos);
	if (!name) {
		return SLIM_E_EXCEPTION;
	}
	if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp)&& (name->fLength==4 || name->fLength==9))
	{
		tmp=1;
	}
	else 
	{
		tmp=0;
	}
	TDOMString_Unlock(name);
	/*Get buffer value: */
	err = TDOMArgs_GetDOMObjAfterToString(in_argv, in_stringPos,in_objPos, &element_obj);
	if (err != SLIM_E_OK || !element_obj || tmp) {
		if(String_ToInt(TDOMString_Lock(name),name->fLength,&tmp) && (name->fLength==4 || name->fLength==9))
		{
			if(tmp<0)
			{
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				return SLIM_E_EXCEPTION;
			}
			if(out_arraySize)
				*out_arraySize=0;
			if(out_linkId)
				*out_linkId=0;
			if(out_offset)
				*out_offset=0;
			if(out_program)
				*out_program=0;
			if(out_type)
				*out_type=0;
			if(out_location)
				*out_location=0;
			if(out_size)
				*out_size=0;
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return SLIM_E_OK;	
		}
		else
		{
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return SLIM_E_EXCEPTION;
		}
	}
	else
	{
		slim_int iftype;
		TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
		/*Get Program value: */
        iftype = TDOMObj_GetInterface(engine_class, element_obj);
		TDOMString_Delete(name);
        if (SLIM_DOM712_IF_WebGLUniformLocation != iftype) {
			return SLIM_E_EXCEPTION;
		}

        hUniform=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
		iUniform=(TWEBGLUniform*)slim_handle_lock(hUniform);
		if(out_arraySize)
			*out_arraySize=iUniform->farraySize;
		if(out_linkId)
			*out_linkId=iUniform->flinkId;
		if(out_offset)
			*out_offset=iUniform->foffset;
		if(out_program)
			*out_program=iUniform->fprogram;
		if(out_type)
			*out_type=iUniform->ftype;
		if(out_location)
			*out_location=iUniform->location;
		if(out_size)
			*out_size=iUniform->fsize;
		slim_handle_unlock(hUniform);
	}
	return SLIM_E_OK;
}

slim_bool DOM712_Validate_Texture(slim_int texture,slim_int * num)
{
	switch(texture)
	{
	case WEBGL_TEXTURE0:
		*num=0;
		break;
	case WEBGL_TEXTURE1:
		*num=1;
		break;
	case WEBGL_TEXTURE2:
		*num=2;
		break;
	case WEBGL_TEXTURE3:
		*num=3;
		break;
	case WEBGL_TEXTURE4:
		*num=4;
		break;
	case WEBGL_TEXTURE5:
		*num=5;
		break;
	case WEBGL_TEXTURE6:
		*num=6;
		break;
	case WEBGL_TEXTURE7:
		*num=7;
		break;
	case WEBGL_TEXTURE8:
		*num=8;
		break;
	case WEBGL_TEXTURE9:
		*num=9;
		break;
	case WEBGL_TEXTURE10:
		*num=10;
		break;
	case WEBGL_TEXTURE11:
		*num=11;
		break;
	case WEBGL_TEXTURE12:
		*num=12;
		break;
	case WEBGL_TEXTURE13:
		*num=13;
		break;
	case WEBGL_TEXTURE14:
		*num=14;
		break;
	case WEBGL_TEXTURE15:
		*num=15;
		break;
	case WEBGL_TEXTURE16:
		*num=16;
		break;
	case WEBGL_TEXTURE17:
		*num=17;
		break;
	case WEBGL_TEXTURE18:
		*num=18;
		break;
	case WEBGL_TEXTURE19:
		*num=19;
		break;
	case WEBGL_TEXTURE20:
		*num=20;
		break;
	case WEBGL_TEXTURE21:
		*num=21;
		break;
	case WEBGL_TEXTURE22:
		*num=22;
		break;
	case WEBGL_TEXTURE23:
		*num=23;
		break;
	case WEBGL_TEXTURE24:
		*num=24;
		break;
	case WEBGL_TEXTURE25:
		*num=25;
		break;
	case WEBGL_TEXTURE26:
		*num=26;
		break;
	case WEBGL_TEXTURE27:
		*num=27;
		break;
	case WEBGL_TEXTURE28:
		*num=28;
		break;
	case WEBGL_TEXTURE29:
		*num=29;
		break;
	case WEBGL_TEXTURE30:
		*num=30;
		break;
	case WEBGL_TEXTURE31:
		*num=31;
		break;
	default:
		return slim_false;
	}
	return slim_true;
}

void
DOM712_Method_activeTexture(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int texture;
	slim_int val;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;

#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_activeTexture);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method activeTexture()"));
	SLIM_DP(("DOM712_Method_activeTexture"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long texture}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_activeTexture->fArgs) {
	} 
	else 
	{
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "activeTexture()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &texture)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(DOM712_Validate_Texture(texture,&val))
	{
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glActiveTexture(texture);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "activeTexture()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_attachShader(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int program;
	slim_handle hprogram,hshader;
	slim_int shader;
	slim_handle hWebGLInstanceID;
	slim_handle parent;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int err,err2;
	slim_int type;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_attachShader);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method attachShader()"));
	SLIM_DP(("DOM712_Method_attachShader"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {WebGLProgram program,  WebGLShader shader}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_attachShader->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "attachShader()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	/*Get Program value: */
	err=GetProgramValue(in_engine,0,2,in_argv,&hprogram);
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{

		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	/*Get shader value: */
	err2=GetShaderValue(in_engine,1,3,in_argv,&shader,&hshader,&parent,&type);
	if(err2==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err2==SLIM_E_NOTSUPPORTED)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	else if(err2==err && err==SLIM_E_OK)
	{

		if(hshader)
		{
			TWEBGLShader* ishader=slim_handle_lock(hshader);
			if(ishader->fremoved)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hshader);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			slim_handle_unlock(hshader);
		}
		if(hprogram)
		{
			TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
			if(hWebGLInstanceID!=parent || iprogram->fparent!=parent || iprogram->fremoved)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hprogram);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}

			if(iprogram->fAScount)
			{
				slim_handle* shaders=slim_handle_lock(iprogram->fASList);
				slim_int i;
				slim_handle newShaderList;
				slim_handle* newShaders;
				TWEBGLShader* ishader;
				for(i=0;i<iprogram->fAScount;i++)
				{
					ishader=(TWEBGLShader*)slim_handle_lock(shaders[i]);
					if(ishader->fshader==shader || ishader->ftype==type)
					{
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
						slim_handle_unlock(hprogram);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_unlock(iprogram->fASList);
						TScriptEngine_SetReturn_void(in_engine);
						return;
					}
					slim_handle_unlock(shaders[i]);
				}
				newShaderList=slim_handle_alloc(sizeof(slim_handle)*(iprogram->fAScount+1));
				if(!newShaderList){
					TScriptEngine_SetMemoryError(in_engine);
					slim_handle_unlock(hprogram);
					slim_handle_unlock(hWebGLInstanceID);
					slim_handle_unlock(iprogram->fASList);
					return;
				}
				newShaders=slim_handle_lock(newShaderList);
				slim_memcpy(newShaders,shaders,sizeof(slim_handle)*(iprogram->fAScount));
				newShaders[iprogram->fAScount]=hshader;
				iprogram->fAScount+=1;
				slim_handle_unlock(newShaderList);
				slim_handle_unlock(iprogram->fASList);
				slim_handle_free(iprogram->fASList);
				iprogram->fASList=newShaderList;
			}
			else
			{
				slim_handle newShaderList;
				slim_handle* newShaders;
				newShaderList=slim_handle_alloc(sizeof(slim_handle));
				if(!newShaderList){
					TScriptEngine_SetMemoryError(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					slim_handle_unlock(hprogram);
					return;
				}
				newShaders=slim_handle_lock(newShaderList);
				newShaders[0]=hshader;
				iprogram->fAScount+=1;
				slim_handle_unlock(newShaderList);
				iprogram->fASList=newShaderList;
			}
			program=iprogram->fprogram;
			slim_handle_unlock(hprogram);
		}
		else program=0;
		
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glAttachShader(program,shader);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		slim_handle_unlock(hWebGLInstanceID);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "attachShader()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}

void
DOM712_Method_bindAttribLocation(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int program,index;
	TDOMString name;
	slim_handle hWebGLInstanceID,hprogram;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_char* val_str;
	slim_int err;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_bindAttribLocation);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bindAttribLocation()"));
	SLIM_DP(("DOM712_Method_bindAttribLocation"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {WebGLProgram program,  unsigned long index,  DOMString name}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_bindAttribLocation->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bindAttribLocation()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	/*Get Program value: */
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetProgramValue(in_engine,0,3,in_argv,&hprogram);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{

		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	else if(err==SLIM_E_OK)
	{
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				slim_handle_unlock(hWebGLInstanceID);
				TScriptEngine_SetReturn_void(in_engine);
				return;
		}
		name=TDOMArgs_ToString(in_engine,in_argv,2);
		if (!name) {
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}

		val_str=TDOMString_Lock(name);
		if(name->fLength>2)
		{
			if(val_str[0]=='g' && val_str[1]=='l' && val_str[2]=='_')
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
		}
		{
			slim_int i=0;
			for(;i<name->fLength;i++)
			{
				if(val_str[i]=='\"' || val_str[i]=='$' || val_str[i]=='@' || val_str[i]=='\\' || val_str[i]=='\'' || val_str[i]=='`')
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
					slim_handle_unlock(hWebGLInstanceID);
					TDOMString_Unlock(name);
					TDOMString_Delete(name);
					
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
			}
		}
		
		if(hprogram)
		{
			TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
			if(hWebGLInstanceID!=iprogram->fparent)
			{
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hprogram);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			program=iprogram->fprogram;
			slim_handle_unlock(hprogram);
		}
		else program=0;
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glBindAttribLocation(program,index,(GLchar*)val_str);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		slim_handle_unlock(hWebGLInstanceID);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bindAttribLocation()");
	TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_bindBuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{

#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int target,buffer;
	slim_handle hWebGLInstanceID,hWebGLBuffer=0;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int bufferBindType;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_bindBuffer);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bindBuffer()"));
	SLIM_DP(("DOM712_Method_bindBuffer"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  WebGLBuffer buffer}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_bindBuffer->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bindBuffer()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(!(target==WEBGL_ELEMENT_ARRAY_BUFFER || target==WEBGL_ARRAY_BUFFER))
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	else
	{
		slim_handle hparent;
		slim_int err=GetBufferValue(in_engine,1,2,in_argv,&buffer,&bufferBindType,target,&hWebGLBuffer,&hparent);
		if(hparent!=hWebGLInstanceID && hWebGLBuffer)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		if(err==SLIM_E_EXCEPTION)
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}

		if(!(bufferBindType == target || bufferBindType==0))
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		if(target==WEBGL_ELEMENT_ARRAY_BUFFER)
		{
			if(err==SLIM_E_OK)
			{
				iWebGLInstanceID->fcurrentElementBuffer=hWebGLBuffer;
				iWebGLInstanceID->anybuffer|=WEBGL_ELEMENT_ARRAY_BUFFER_BINDED;
			}
			else
			{
				iWebGLInstanceID->fcurrentElementBuffer=0;
				iWebGLInstanceID->anybuffer&=~ WEBGL_ELEMENT_ARRAY_BUFFER_BINDED;
			}	
			webGLbindBufferPeer(iWebGLInstanceID,target,buffer);
		}
		else if(target==WEBGL_ARRAY_BUFFER)
		{

			if(err==SLIM_E_OK)
			{
				iWebGLInstanceID->fcurrentArrayBuffer=hWebGLBuffer;
				iWebGLInstanceID->anybuffer|=WEBGL_ARRAY_BUFFER_BINDED;
			}
			else
			{
				iWebGLInstanceID->fcurrentArrayBuffer=0;
				iWebGLInstanceID->anybuffer&=~ WEBGL_ARRAY_BUFFER_BINDED;
			}
			webGLbindBufferPeer(iWebGLInstanceID,target,buffer);
		}
		else if(target==0)
		{
			if(err==SLIM_E_OK)
			{
				iWebGLInstanceID->anybuffer|=WEBGL_ANY_BUFFER_BINDED;
			}
			else
			{
				iWebGLInstanceID->anybuffer&=~ WEBGL_ANY_BUFFER_BINDED;
			}
			webGLbindBufferPeer(iWebGLInstanceID,target,buffer);
			
		}
		else
		{
			iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
		}
	}
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bindBuffer()");
	TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_bindFramebuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int target;
	GLuint framebuffer;
	slim_handle hWebGLInstanceID,hWebGLFramebuffer;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_bindFramebuffer);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bindFramebuffer()"));
	SLIM_DP(("DOM712_Method_bindFramebuffer"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  WebGLFramebuffer framebuffer}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_bindFramebuffer->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bindFramebuffer()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	if(target!=WEBGL_FRAMEBUFFER)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
	}
	else
	{	
		slim_handle parent;
		slim_int err=GetFramebufferValue(in_engine,1,2,in_argv,&framebuffer,slim_nil,slim_nil,slim_nil,&hWebGLFramebuffer,&parent);
		if(err==SLIM_E_EXCEPTION)
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		else if (err==SLIM_E_OK)
		{
			if(hWebGLInstanceID!=parent)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			iWebGLInstanceID->framebuffer=framebuffer;
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glBindFramebuffer(GL_FRAMEBUFFER,(GLuint)framebuffer);		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			if(hWebGLFramebuffer)
				iWebGLInstanceID->fCurrentFramebuffer=hWebGLFramebuffer;
		}
		else if (err=SLIM_E_NOTSUPPORTED)
		{
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
#ifdef WEBGL_RTT
			glBindFramebuffer(GL_FRAMEBUFFER,(GLuint)iWebGLInstanceID->fdestFramebuffer);
#else
			glBindFramebuffer(GL_FRAMEBUFFER,0);
#endif
		}
	}
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bindFramebuffer()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_bindRenderbuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int target;
	GLuint renderbuffer;
	slim_handle hWebGLInstanceID,hWebGLRenderInstance;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_bindRenderbuffer);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bindRenderbuffer()"));
	SLIM_DP(("DOM712_Method_bindRenderbuffer"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  WebGLRenderbuffer renderbuffer}, exceptions = {}
	 */
	
	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_bindRenderbuffer->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bindRenderbuffer()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(target!=WEBGL_RENDERBUFFER)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
	}
	else
	{
		slim_handle parent;
		slim_int err=GetRenderBufferValue(in_engine,1,2,in_argv,&renderbuffer,slim_nil,slim_nil,&hWebGLRenderInstance,&parent);
		if(err==SLIM_E_EXCEPTION)
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		else
		{
			if(hWebGLInstanceID!=parent && hWebGLRenderInstance)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
	
			iWebGLInstanceID->fcurrentRenderBuffer=hWebGLRenderInstance;
			if(target==WEBGL_RENDERBUFFER)
			{
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glBindRenderbuffer(target,renderbuffer);
			}
			else
			{
				iWebGLInstanceID->invalidOp=WEBGL_INVALID_VALUE;
			}	
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
		}
		slim_handle_unlock(hWebGLInstanceID);
	}	
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bindRenderbuffer()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_bindTexture(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int target;
	GLuint texture;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hWebGLTexture=0;
	slim_handle parent;
	slim_int err;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_bindTexture);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bindTexture()"));
	SLIM_DP(("DOM712_Method_bindTexture"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  WebGLTexture texture}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_bindTexture->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bindTexture()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	/*Get texture value: */
	err=GetTextureValue(in_engine,1,2,in_argv,&texture,&hWebGLTexture,&parent);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_OK || err==SLIM_E_NOTSUPPORTED)
	{
		if(hWebGLInstanceID!=parent && hWebGLTexture)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		switch(target){
		case WEBGL_TEXTURE_2D :
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTexture2D);
			textures[iWebGLInstanceID->factiveTexture]=hWebGLTexture;
			slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			/*iWebGLInstanceID->texture=texture;*/
			glBindTexture(target,texture);			
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			break;
		}
		case WEBGL_TEXTURE_CUBE_MAP:
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
			textures[iWebGLInstanceID->factiveTexture]=hWebGLTexture;
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			/*iWebGLInstanceID->texture=texture;*/
			glBindTexture(target,texture);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
			break;
		}
		default :
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
			break;
		}
	}
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bindTexture()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_blendColor(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_double red, green, blue, alpha;
	slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_blendColor);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method blendColor()"));
	SLIM_DP(("DOM712_Method_blendColor"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {float red,  float green,  float blue,  float alpha}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_blendColor->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "blendColor()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &red, &finite)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &green, &finite)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &blue, &finite)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &alpha, &finite)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glBlendColor((GLfloat)red,(GLfloat)green,(GLfloat)blue,(GLfloat)alpha);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "blendColor()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}
slim_bool DOM712_Validate_blendEquation(slim_int mode)
{
	switch(mode)
	{
	case WEBGL_FUNC_ADD:
	case WEBGL_FUNC_SUBTRACT:
	case WEBGL_FUNC_REVERSE_SUBTRACT:
		return slim_true;
		break;
	default:
		return slim_false;
	}
}


void
DOM712_Method_blendEquation(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int mode;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_blendEquation);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method blendEquation()"));
	SLIM_DP(("DOM712_Method_blendEquation"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long mode}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_blendEquation->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "blendEquation()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &mode)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);	

	if(!DOM712_Validate_blendEquation(mode))
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glBlendEquation(mode);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "blendEquation()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}

void
DOM712_Method_blendEquationSeparate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int modeRGB, modeAplha;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_blendEquationSeparate);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method blendEquationSeparate()"));
	SLIM_DP(("DOM712_Method_blendEquationSeparate"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long modeRGB,  unsigned long modeAlpha}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_blendEquationSeparate->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "blendEquationSeparate()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &modeRGB)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &modeAplha)) {
	TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(!DOM712_Validate_blendEquation(modeRGB))
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(!DOM712_Validate_blendEquation(modeAplha))
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glBlendEquationSeparate(modeRGB,modeAplha);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "blendEquationSeparate()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}
slim_bool
DOM712_Validate_blendFunc(slim_int sfactor,slim_int dfactor)
{

	if((sfactor==WEBGL_CONSTANT_COLOR || sfactor==WEBGL_ONE_MINUS_CONSTANT_COLOR) && (dfactor==WEBGL_CONSTANT_ALPHA || dfactor==WEBGL_ONE_MINUS_CONSTANT_ALPHA))
		return slim_false;
	else if((dfactor==WEBGL_CONSTANT_COLOR || dfactor==WEBGL_ONE_MINUS_CONSTANT_COLOR) && (sfactor==WEBGL_CONSTANT_ALPHA || sfactor==WEBGL_ONE_MINUS_CONSTANT_ALPHA))
		return slim_false;
	else return slim_true;
}
void
DOM712_Method_blendFunc(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int sfactor, dfactor;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_blendFunc);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method blendFunc()"));
	SLIM_DP(("DOM712_Method_blendFunc"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long sfactor,  unsigned long dfactor}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_blendFunc->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "blendFunc()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &sfactor)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &dfactor)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(DOM712_Validate_blendFunc(sfactor,dfactor))
	{
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glBlendFunc(sfactor,dfactor);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	else
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
	}
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "blendFunc()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_blendFuncSeparate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int srcRGB,dstRGB,srcALPHA,dstALPHA;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_blendFuncSeparate);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method blendFuncSeparate()"));
	SLIM_DP(("DOM712_Method_blendFuncSeparate"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long srcRGB,  unsigned long dstRGB, unsigned long srcAlpha,  unsigned long dstAlpha}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_blendFuncSeparate->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "blendFuncSeparate()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &srcRGB)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &dstRGB)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &srcALPHA)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &dstALPHA)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(DOM712_Validate_blendFunc(srcRGB,dstRGB))
	{
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glBlendFuncSeparate(srcRGB,dstRGB,srcALPHA,dstALPHA);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	else
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
	}
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "blendFuncSeparate()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_bufferData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int target;
	TScriptEngineClass  * engine_class=TScriptEngine_Class(in_engine);
	slim_int iftype;
	slim_int err;
	slim_int size;
	WebGLArrayInfo *info;
	slim_int usage;
	TDOMObj v;
	slim_bool failFlag;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hinfo;
	slim_byte* array;

#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG	
	SLIM_ENTER(DOM712_Method_bufferData);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bufferData()"));
	SLIM_DP(("DOM712_Method_bufferData"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  GLsizeiptr size,  unsigned long usage}, exceptions = {}
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  ArrayBufferView data,  unsigned long usage}, exceptions = {}
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  ArrayBuffer data,  unsigned long usage}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_bufferData->fArgs) {
	} 
	else 
	{
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bufferData()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &usage)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(!((target==WEBGL_ARRAY_BUFFER || target== WEBGL_ELEMENT_ARRAY_BUFFER) && ( usage==WEBGL_STATIC_DRAW || usage==WEBGL_DYNAMIC_DRAW || usage==WEBGL_STREAM_DRAW)))
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	failFlag=!TDOMArgs_ToNumber(in_engine, in_argv, 1, &size);

	err = TDOMArgs_GetDOMObj(in_argv, 1, &v);

	if (!(err != SLIM_E_OK || !v || size<0)) {
		slim_int size=0;
		iftype = TDOMObj_GetInterface(engine_class, v);
		if (!isWebGLArray(iftype))
			if (SLIM_DOM712_IF_ArrayBuffer!= iftype)
			{
				TScriptEngine_SetReturn_void(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
		hinfo=TDOMObj_GetWebGLObjectValue(engine_class,v);
		info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
		array=(slim_byte*)slim_handle_lock(info->farray);
		array+=info->fbyteOffset;
		switch(iftype) {
		case SLIM_DOM712_IF_Float32Array:
			size=(info->fcount)*sizeof(slim_float);
			break;
		case SLIM_DOM712_IF_Int32Array:
			size=(info->fcount)*sizeof(slim_int);
			break;
		case SLIM_DOM712_IF_Uint32Array:
			size=(info->fcount)*sizeof(slim_word);
			break;
		case SLIM_DOM712_IF_Int16Array:
			size=(info->fcount)*sizeof(slim_short);
			break;
		case SLIM_DOM712_IF_Uint16Array:
			size=(info->fcount)*sizeof(slim_half);
			break;
		case SLIM_DOM712_IF_Int8Array:
			size=(info->fcount)*sizeof(slim_tiny);
			break;
		case SLIM_DOM712_IF_Uint8Array:
			size=(info->fcount)*sizeof(slim_byte);
			break;
		case SLIM_DOM712_IF_ArrayBuffer:
			size=(info->fcount)*sizeof(slim_byte);
			break;
		}

		if(size)
		{
			slim_handle hbuffer=0;
			if(target==WEBGL_ARRAY_BUFFER && iWebGLInstanceID->fcurrentArrayBuffer)
			{
				hbuffer=iWebGLInstanceID->fcurrentArrayBuffer;
			}
			else if(target==WEBGL_ELEMENT_ARRAY_BUFFER && iWebGLInstanceID->fcurrentElementBuffer)
			{
				hbuffer=iWebGLInstanceID->fcurrentElementBuffer;
			}
			if(hbuffer)
			{
				TWEBGLBufferInstance* buffer=(TWEBGLBufferInstance*)slim_handle_lock(hbuffer);
				slim_handle hinfo2=slim_handle_alloc(sizeof(WebGLArrayInfo));
				WebGLArrayInfo* iinfo=slim_handle_lock(hinfo2);
				slim_byte* idstArray;
				buffer->fsize=size;	
				
				if(!hinfo2){
					TScriptEngine_SetMemoryError(in_engine);
					slim_handle_unlock(hinfo2);
					return;
				}
				iinfo->farray=slim_handle_alloc(info->fbyteLength);
				
				if(!iinfo->farray){
					TScriptEngine_SetMemoryError(in_engine);
					slim_handle_unlock(hinfo2);
					slim_handle_free(hinfo2);
					return;
				}
				idstArray=slim_handle_lock(iinfo->farray);
				slim_memcpy(idstArray,array,info->fbyteLength);
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				if(iWebGLInstanceID->anybuffer)
					glBufferData(target,size,idstArray,usage);
				else
					iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif

				slim_handle_unlock(iinfo->farray);
				iinfo->fBufferUseCnt=slim_true;
				iinfo->fbyteLength=info->fbyteLength;
				iinfo->fbyteOffset=0;
				iinfo->fcellSize=info->fcellSize;
				iinfo->fcount=info->fcount;
				iinfo->fmaxCount=info->fmaxCount;
				slim_handle_unlock(hinfo2);
				if(buffer->farray)
				{
					WebGLArrayInfo* iinfo=slim_handle_lock(buffer->farray);
					slim_handle_free(iinfo->farray);
					slim_handle_unlock(buffer->farray);
					slim_handle_free(buffer->farray);
				}
				buffer->farray=hinfo2;
				slim_handle_unlock(hbuffer);
			}
			else
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			}
		}
		slim_handle_unlock(hWebGLInstanceID);
		slim_handle_unlock(info->farray);
		slim_handle_unlock(hinfo);

	}
	else if(!failFlag && size>-1)
	{
		slim_handle hbuffer=0;
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		if(!iWebGLInstanceID->anybuffer)
		{
			iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}

		if(target==WEBGL_ARRAY_BUFFER && iWebGLInstanceID->fcurrentArrayBuffer)
		{
			hbuffer=iWebGLInstanceID->fcurrentArrayBuffer;
		}
		else if(target==WEBGL_ELEMENT_ARRAY_BUFFER && iWebGLInstanceID->fcurrentElementBuffer)
		{
			hbuffer=iWebGLInstanceID->fcurrentElementBuffer;
		}
		if(hbuffer)
		{
			TWEBGLBufferInstance* buffer=(TWEBGLBufferInstance*)slim_handle_lock(hbuffer);
			slim_handle hinfo2=slim_handle_alloc(sizeof(WebGLArrayInfo));
			WebGLArrayInfo* iinfo=slim_handle_lock(hinfo2);
			if(!hinfo2){
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hinfo2);
				return;
			}
			buffer->fsize=size;
			
			iinfo->farray=slim_handle_zeroalloc(size);
			if(!iinfo->farray){
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hinfo2);
				slim_handle_free(hinfo2);
				return;
			}
			glBufferData(target,size,slim_handle_lock(iinfo->farray),usage);
			slim_handle_unlock(iinfo->farray);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			iinfo->fBufferUseCnt=slim_true;
			iinfo->fbyteLength=size;
			iinfo->fbyteOffset=0;
			iinfo->fcellSize=1;
			iinfo->fcount=size;
			iinfo->fmaxCount=size;
			slim_handle_unlock(hinfo2);
			if(buffer->farray)
			{
				WebGLArrayInfo* iinfo=slim_handle_lock(buffer->farray);
				slim_handle_free(iinfo->farray);
				slim_handle_unlock(buffer->farray);
				slim_handle_free(buffer->farray);
			}
			buffer->farray=hinfo2;
			slim_handle_unlock(hbuffer);
		}
	slim_handle_unlock(hWebGLInstanceID);
	}
	else
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bufferData()");
	                TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
} 


void
DOM712_Method_bufferSubData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int target;
	TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
	slim_int iftype;
	slim_int err;
	slim_int offset,param;
	slim_handle hinfo;
	slim_byte* array;
	WebGLArrayInfo *info;
	TDOMObj v;
	TDOMValue val;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int cellSize=0;
	slim_int bndTarget=0;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_bufferSubData);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bufferSubData()"));
	SLIM_DP(("DOM712_Method_bufferSubData"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  long offset,  ArrayBufferView data}, exceptions = {}
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  long offset,  ArrayBuffer data}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_bufferSubData->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bufferSubData()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &offset)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(offset<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	
	err=TDOMArgs_GetDOMObjAfterToString(in_argv, 2,3, &v);
	if (err != SLIM_E_OK || !v) {

		TDOMArgs_GetItemAfterToString(in_argv, 2,3, &val);
		if(jsFValue_BelongsToArrayClass(val))
		{
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			return;
		}
		else
		{
			slim_char* message;
			slim_int tmp;
			TDOMString name;
			name=TDOMArgs_ToString(in_engine,in_argv,2);
			if (!name) {
				TScriptEngine_SetReturn_void(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
			message=TDOMString_Lock(name);
			if(String_ToInt(message,name->fLength,&tmp) && name->fLength==4)
			{
				TScriptEngine_SetReturn_void(in_engine);
			}
			else
			{
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			}
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	
	iftype = TDOMObj_GetInterface(engine_class, v);
	
	if (!isWebGLArray(iftype))
	if (SLIM_DOM712_IF_ArrayBuffer!= iftype)
	{
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}


	if(target==WEBGL_ARRAY_BUFFER)
		bndTarget=WEBGL_ARRAY_BUFFER_BINDED;
	else if(target==WEBGL_ELEMENT_ARRAY_BUFFER)
		bndTarget=WEBGL_ELEMENT_ARRAY_BUFFER_BINDED;
	else if(target==0)
		bndTarget=WEBGL_ANY_BUFFER_BINDED;

	if(iWebGLInstanceID->anybuffer & bndTarget)
	{
		hinfo=TDOMObj_GetWebGLObjectValue(engine_class,v);
		info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetBufferParameteriv(target,WEBGL_BUFFER_SIZE,&param);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		if(info->fbyteLength<=param-offset)
		{
			slim_handle hbuffer;

			if(target==WEBGL_ARRAY_BUFFER && iWebGLInstanceID->fcurrentArrayBuffer)
			{
				hbuffer=iWebGLInstanceID->fcurrentArrayBuffer;
			}
			else if(target==WEBGL_ELEMENT_ARRAY_BUFFER && iWebGLInstanceID->fcurrentElementBuffer)
			{
				hbuffer=iWebGLInstanceID->fcurrentElementBuffer;
			}
			if(hbuffer)
			{
				TWEBGLBufferInstance* buffer=(TWEBGLBufferInstance*)slim_handle_lock(hbuffer);
				WebGLArrayInfo* iinfo=slim_handle_lock(buffer->farray);
				slim_byte* idst;
				if(iinfo->fbyteLength+offset<info->fbyteLength)
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
					TScriptEngine_SetReturn_void(in_engine);
					slim_handle_unlock(buffer->farray);
					slim_handle_unlock(hbuffer);
					slim_handle_unlock(hinfo);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}

				idst=slim_handle_lock(iinfo->farray);
				array=(slim_byte*)slim_handle_lock(info->farray);
		
				slim_memcpy(idst+offset,array+info->fbyteOffset,info->fbyteLength);
				if(iWebGLInstanceID->anybuffer)
				{
					glBufferSubData(target,offset,info->fbyteLength,idst+offset);
				}
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
				slim_handle_unlock(info->farray);
				slim_handle_unlock(iinfo->farray);
				slim_handle_unlock(buffer->farray);
				slim_handle_unlock(hbuffer);
			}
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hinfo);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		else
		{
			slim_handle_unlock(hinfo);
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
		}	
	}
	else
	{
		slim_handle_unlock(hinfo);
		webGLsetError(iWebGLInstanceID, WEBGL_INVALID_OPERATION);
		slim_handle_unlock(hWebGLInstanceID);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
        /* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bufferSubData()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_checkFramebufferStatus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int target;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_checkFramebufferStatus);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method checkFramebufferStatus()"));
	SLIM_DP(("DOM712_Method_checkFramebufferStatus"));
#endif
	/*
	   WebGLRenderingContext     retval = unsignedlong, args = {unsigned long target}, exceptions = {}
	*/

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_checkFramebufferStatus->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "checkFramebufferStatus()");
	}

    #ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) {
                return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);        
       	 	
	if(target!=WEBGL_FRAMEBUFFER)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_long(in_engine,0);
	}
	else
	{
		if(iWebGLInstanceID->fframeInvalidOp)
		{
			TScriptEngine_SetReturn_long(in_engine,iWebGLInstanceID->fframeInvalidOp);
		}
		else{
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
#ifndef WEBGL_RTT

#else	
			
#endif
			TScriptEngine_SetReturn_long(in_engine,glCheckFramebufferStatus(target));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
		}	
	}
	slim_handle_unlock(hWebGLInstanceID);
#else  /* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "checkFramebufferStatus()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_clear(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int mask;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_clear);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clear()"));
	SLIM_DP(("DOM712_Method_clear"));
#endif
        /*
	   WebGLRenderingContext     retval = void, args = {unsigned long mask}, exceptions = {}
         */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_clear->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "clear()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &mask)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	{
		slim_int maxValue=WEBGL_DEPTH_BUFFER_BIT | WEBGL_STENCIL_BUFFER_BIT | WEBGL_COLOR_BUFFER_BIT;
		if(mask==0 || mask&~maxValue)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
	}
	if(iWebGLInstanceID->fframeInvalidOp)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_FRAMEBUFFER_OPERATION);
	}
	else
	{
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		iWebGLInstanceID->wglcalled = 1;
		glClear(mask);	
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else  /* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clear()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_clearColor(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_double red, green, blue, alpha;
	slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_clearColor);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clearColor()"));
	SLIM_DP(("DOM712_Method_clearColor"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {float red,  float green,  float blue,  float alpha}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_clearColor->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "clearColor()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &red, &finite)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &green, &finite)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &blue, &finite)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
                return;
	}

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &alpha, &finite)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glClearColor((GLfloat)red,(GLfloat)green,(GLfloat)blue,(GLfloat)alpha);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clearColor()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_clearDepth(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_double depth;
	slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_clearDepth);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clearDepth()"));
	SLIM_DP(("DOM712_Method_clearDepth"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {float depth}, exceptions = {}
	*/

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_clearDepth->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "clearDepth()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &depth, &finite)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glClearDepthf((slim_float)depth);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clearDepth()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_clearStencil(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int s;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_clearStencil);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clearStencil()"));
	SLIM_DP(("DOM712_Method_clearStencil"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {long s}, exceptions = {}
	*/

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_clearStencil->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "clearStencil()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &s)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glClearStencil(s);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clearStencil()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_colorMask(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	GLboolean red, green, blue, alpha;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_colorMask);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method colorMask()"));
	SLIM_DP(("DOM712_Method_colorMask"));
#endif
        /*
	   WebGLRenderingContext     retval = void, args = {boolean red,  boolean green,  boolean blue,  boolean alpha}, exceptions = {}
         */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_colorMask->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "colorMask()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	red=TDOMArgs_ToBoolean(in_engine, in_argv, 0);
	green=TDOMArgs_ToBoolean(in_engine, in_argv, 1);
	blue=TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	alpha=TDOMArgs_ToBoolean(in_engine, in_argv, 3);

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	{
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glColorMask(red,green,blue,alpha);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "colorMask()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_compileShader(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int shader;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int err;
	slim_handle parent,hshader;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_compileShader);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method compileShader()"));
	SLIM_DP(("DOM712_Method_compileShader"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {WebGLShader shader}, exceptions = {}
	*/

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_compileShader->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "compileShader()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	/*Get shader value: */
	err=GetShaderValue(in_engine,0,1,in_argv,&shader,&hshader,&parent,slim_nil);
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch (err){
	case SLIM_E_EXCEPTION: 
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;

	case SLIM_E_NOTSUPPORTED:
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;

	case SLIM_E_OK:

		if(hWebGLInstanceID!=parent)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_boolean(in_engine,slim_false);
			return;
		}
		if(hshader)
		{
			TWEBGLShader* ishader=slim_handle_lock(hshader);
			if(ishader->fremoved)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
				slim_handle_unlock(hshader);
				slim_handle_unlock(hWebGLInstanceID);
				TScriptEngine_SetReturn_boolean(in_engine,slim_false);
				return;
			}
			slim_handle_unlock(hshader);
		}
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glCompileShader(shader);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		{
			slim_char* info_source =slim_nil;
			slim_int len;
			slim_int param;
			slim_int out_len;
			TWEBGLShader* ishader;
			glGetShaderiv(shader,WEBGL_INFO_LOG_LENGTH,&len);		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			if(len>1000)
				len=1000;
			info_source=(slim_char*)slim_memory_alloc(sizeof(slim_char)*len+1);
			if(!info_source){
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				TScriptEngine_SetReturn_boolean(in_engine,slim_false);
				return;
			}
			glGetShaderiv(shader,GL_INFO_LOG_LENGTH,&param);
			glGetShaderInfoLog(shader,param+1,&out_len,(GLchar*)info_source);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
#ifdef SLIM_CONFIG_DEBUG
			SLIM_DP(("\n info_source:%s\n",info_source));
#endif
			ishader=slim_handle_lock(hshader);
			ishader->fcompiled=slim_true;
			
			if(info_source[0]!='N' && out_len )
			{
				slim_int i=0;
				slim_char* correct=(slim_char*)"syntax error";
				slim_bool ok=slim_true;
				for(;i<11;i++)
				{
					if(info_source[out_len-3-11+i]!=correct[i])
					{
						ok=slim_false;
						break;
					}
				}
				ishader->fcompiled=ok;
				slim_handle_unlock(hWebGLInstanceID);
				slim_memory_free(info_source);
				TScriptEngine_SetReturn_boolean(in_engine,ok);
				return;
			}
			slim_handle_unlock(hshader);
			slim_memory_free(info_source);
		}
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_boolean(in_engine,slim_true);
		/*everything ok*/
		return;
	default: 
		TScriptEngine_SetReturn_boolean(in_engine,slim_false);
		break;
	}
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "compileShader()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_copyTexImage2D(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int target,level,internalformat,x,y,width,height,border;
	slim_handle hWebGLInstanceID,hWebGLTexture;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLTexture* iWebGLTexture;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_copyTexImage2D);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method copyTexImage2D()"));
	SLIM_DP(("DOM712_Method_copyTexImage2D"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  long level,  unsigned long internalformat, long x,  long y,  long width,  long height, long border}, exceptions = {}
	*/

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_copyTexImage2D->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "copyTexImage2D()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &level)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &internalformat)) {
        TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &x)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &y)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 5, &width)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 6, &height)) { 
                TScriptEngine_SetReturn_void(in_engine);
                return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 7, &border)) { 
                TScriptEngine_SetReturn_void(in_engine);
                return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	if(iWebGLInstanceID->fframeInvalidOp)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_FRAMEBUFFER_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	switch(internalformat)
	{
		case WEBGL_RGBA:
		case WEBGL_RGB:
		case WEBGL_ALPHA:
		case WEBGL_LUMINANCE:
		case WEBGL_LUMINANCE_ALPHA:
			break;
		default:
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
	}

	switch(target)
	{
		case WEBGL_TEXTURE_2D:
			{
				slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTexture2D);
				if(!textures[iWebGLInstanceID->factiveTexture])
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
					slim_handle_unlock(hWebGLInstanceID);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
				hWebGLTexture=textures[iWebGLInstanceID->factiveTexture];
				slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
			}
			break;
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_X:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Y:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Z:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_X:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Y:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Z:
			{
				slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
				if(!textures[iWebGLInstanceID->factiveTexture])
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
					slim_handle_unlock(hWebGLInstanceID);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
				hWebGLTexture=textures[iWebGLInstanceID->factiveTexture];
				slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
			}
			break;
		default:
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;	
	}
	if(width<0 || height<0 || border!=0 || level<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if((width % 2 || height % 2) && level>0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

	iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);

	iWebGLTexture->fheight=height;
	iWebGLTexture->fwidth=width;
	if((width>1 && width%2)  || (height>1 && height%2))
	{
		iWebGLTexture->fisNPOT=slim_true;
	}
	slim_handle_unlock(hWebGLTexture);
	
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	{
		slim_tiny* buf =slim_memory_zeroalloc(width*height*4);
		if(!buf){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			slim_handle_unlock(hWebGLTexture);
			return;
			}
		glTexImage2D(target,level,internalformat,width,height,0,WEBGL_RGBA,WEBGL_UNSIGNED_BYTE,(slim_opaque)buf);
		slim_memory_free(buf);
	}

/*	if(y<iWebGLInstanceID->fheight && x<iWebGLInstanceID->fwidth)*/
	
	glCopyTexImage2D(target,level,internalformat,x,y,width,height,border);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif

	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "copyTexImage2D()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_copyTexSubImage2D(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int target,level,xoffset,yoffset,x,y,width,height;
	slim_handle hWebGLInstanceID,hWebGLTexture;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLTexture* iWebGLTexture;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_copyTexSubImage2D);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method copyTexSubImage2D()"));
	SLIM_DP(("DOM712_Method_copyTexSubImage2D"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long target,  long level,  long xoffset,  long yoffset, long x,  long y,  long width,  long height}, exceptions = {}
	*/

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_copyTexSubImage2D->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "copyTexSubImage2D()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &level)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &xoffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &yoffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &x)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 5, &y)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 6, &width)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 7, &height)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iWebGLInstanceID->fframeInvalidOp)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_FRAMEBUFFER_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(xoffset<0 || yoffset<0 || width<0 || height<0 || level<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	if(level>slim_log2(WEBGL_MAX_TEXTURE_SIZE)){
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}

	switch(target){
	case WEBGL_TEXTURE_2D :
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTexture2D);
			hWebGLTexture=textures[iWebGLInstanceID->factiveTexture];
			slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
		}
		break;
	case WEBGL_TEXTURE_CUBE_MAP:
	case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_X :
	case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Y :
	case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Z :
	case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_X :
	case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Y :
	case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Z :
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
			hWebGLTexture=textures[iWebGLInstanceID->factiveTexture];
			slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
		}
		break;
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	if(hWebGLTexture)
	{
		iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);

		if(width>iWebGLTexture->fwidth || height>iWebGLTexture->fheight )
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		else
		{
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glCopyTexSubImage2D(target,level,xoffset,yoffset,x,y,width,height);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
		}
		slim_handle_unlock(hWebGLTexture);
	}
	else
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
	}
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "copyTexSubImage2D()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_createBuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	TDOMObj buffer;
	TWEBGLBufferInstance* iWebGLBufferInstance;
	slim_handle hWebGLInstanceID,hWebGLBufferInstance;
	TWEBGLinstanceID* iWebGLInstanceID;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
#endif
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_createBuffer);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createBuffer()"));
	SLIM_DP(("DOM712_Method_createBuffer"));
#endif
	/*
	   WebGLRenderingContext     retval = WebGLBuffer, args = {}, exceptions = {}
	*/

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_createBuffer->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createBuffer()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	hWebGLBufferInstance=slim_handle_alloc(sizeof(TWEBGLBufferInstance));
	if(!hWebGLBufferInstance){
		TScriptEngine_SetMemoryError(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
	buffer=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLBufferInstance, slim_nil,SLIM_DOM712_IF_WebGLBuffer,slim_true);
	if (TDOMObj_IsNil(buffer))
	{
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_free(hWebGLBufferInstance);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	iWebGLBufferInstance=(TWEBGLBufferInstance*)slim_handle_lock(hWebGLBufferInstance);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glGenBuffers(1,&iWebGLBufferInstance->fbufferid);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError(); 
#endif
	iWebGLBufferInstance->fbindType=0;
	iWebGLBufferInstance->fsize=0;
	iWebGLBufferInstance->fdataType=0;
	iWebGLBufferInstance->farray=0;
	iWebGLBufferInstance->fparent=hWebGLInstanceID;
	slim_handle_unlock(hWebGLBufferInstance);
	TDOMObj_SetWebGLObjectValue(engine_class,buffer,hWebGLBufferInstance);
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_obj(in_engine,buffer);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine, SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createBuffer()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_createFramebuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	TDOMObj frameBuffer;
	slim_handle hWebGLInstanceID,hWebGLFrmInstance;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLFrmBuffInstance* iWebGLFrmInstance;
	GLuint framebuff;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
#endif
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_createFramebuffer);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createFramebuffer()"));
	SLIM_DP(("DOM712_Method_createFramebuffer"));
#endif
	/*
	   WebGLRenderingContext     retval = WebGLFramebuffer, args = {}, exceptions = {}
	*/

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_createFramebuffer->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createFramebuffer()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glGenFramebuffers(1,&framebuff);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif	
	hWebGLFrmInstance=slim_handle_alloc(sizeof(TWEBGLFrmBuffInstance));
	if(!hWebGLFrmInstance){
		TScriptEngine_SetMemoryError(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	iWebGLFrmInstance=(TWEBGLFrmBuffInstance*)slim_handle_lock(hWebGLFrmInstance);
	iWebGLFrmInstance->fbufferid=framebuff;
	iWebGLFrmInstance->fdepthAtt=0;
	iWebGLFrmInstance->fdepthStencilAtt=0;
	iWebGLFrmInstance->fstencilAtt=0;
	iWebGLFrmInstance->fparent=hWebGLInstanceID;
	iWebGLFrmInstance->ftexture=0;
	slim_handle_unlock(hWebGLFrmInstance);

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	frameBuffer=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLFrmInstance, slim_nil,SLIM_DOM712_IF_WebGLFramebuffer,slim_true);
	if (TDOMObj_IsNil(frameBuffer))
	{
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_free(hWebGLFrmInstance);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,frameBuffer, hWebGLFrmInstance);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_obj(in_engine,frameBuffer);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createFramebuffer()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_createProgram(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TDOMObj program;
	slim_handle hWebGLInstanceID,hWebGLProgram;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLProgram* iWebGLProgram;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_createProgram);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createProgram()"));
    SLIM_DP(("DOM712_Method_createProgram"));
#endif
    /*
       WebGLRenderingContext     retval = WebGLProgram, args = {}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_createProgram->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createProgram()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLProgram=slim_handle_alloc(sizeof(TWEBGLProgram));
	if(!hWebGLProgram){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	iWebGLProgram=(TWEBGLProgram*)slim_handle_lock(hWebGLProgram);
    hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	program=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLProgram, slim_nil,SLIM_DOM712_IF_WebGLProgram,slim_true);
	if (TDOMObj_IsNil(program))
	{
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_free(hWebGLProgram);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	iWebGLProgram->flinkId=0;

	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	iWebGLProgram->fprogram=glCreateProgram();
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	iWebGLProgram->fparent=hWebGLInstanceID;
	iWebGLProgram->fAAcount=0;
	iWebGLProgram->fAAList=0;
	iWebGLProgram->fASList=0;
	iWebGLProgram->fAScount=0;
	iWebGLProgram->fremoved=slim_false;
	iWebGLProgram->ftoRemove=slim_false;
	slim_handle_unlock(hWebGLProgram);
    TDOMObj_SetWebGLObjectValue(engine_class, program, hWebGLProgram);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_obj(in_engine,program);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createProgram()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_createRenderbuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TDOMObj renderBuffer;
	GLuint renderbuff;
	slim_handle hWebGLInstanceID,hWebGLRenderInstance;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLRnrBuffInstance* iWebGLRenderInstance;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_createRenderbuffer);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createRenderbuffer()"));
    SLIM_DP(("DOM712_Method_createRenderbuffer"));
#endif
    /*
       WebGLRenderingContext     retval = WebGLRenderbuffer, args = {}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_createRenderbuffer->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createRenderbuffer()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
    hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glGenRenderbuffers(1,&renderbuff);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	hWebGLRenderInstance=slim_handle_alloc(sizeof(TWEBGLRnrBuffInstance));
	if(!hWebGLRenderInstance){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	iWebGLRenderInstance=(TWEBGLRnrBuffInstance*)slim_handle_lock(hWebGLRenderInstance);
	iWebGLRenderInstance->fbufferid=renderbuff;
	iWebGLRenderInstance->fattachment=0;
	iWebGLRenderInstance->finternalFormat=0;
	iWebGLRenderInstance->fparent=hWebGLInstanceID;
	slim_handle_unlock(hWebGLRenderInstance);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	renderBuffer=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLRenderInstance, slim_nil,SLIM_DOM712_IF_WebGLRenderbuffer,slim_true);
	if (TDOMObj_IsNil(renderBuffer))
	{
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_free(hWebGLRenderInstance);
		slim_handle_unlock(hWebGLInstanceID);
		return;
    }
    TDOMObj_SetWebGLObjectValue(engine_class,renderBuffer, hWebGLRenderInstance);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_obj(in_engine,renderBuffer);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createRenderbuffer()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_createShader(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int type;
    TDOMObj shader;
    slim_int shaderpeer;
	slim_handle hWebGLInstanceID,hshader;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLShader* ishader;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_createShader);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createShader()"));
    SLIM_DP(("DOM712_Method_createShader"));
#endif
    /*
       WebGLRenderingContext     retval = WebGLShader, args = {unsigned long type}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_createShader->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createShader()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

    hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(type==WEBGL_VERTEX_SHADER ||type==WEBGL_FRAGMENT_SHADER)
	{		
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		shaderpeer = glCreateShader(type);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif		
		hshader=slim_handle_alloc(sizeof(TWEBGLShader));
		if(!hshader){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		ishader=slim_handle_lock(hshader);
		ishader->fParent=hWebGLInstanceID;
		ishader->fshader=shaderpeer;
		ishader->ftype=type;
		ishader->fremoved=slim_false;
		ishader->ftoRemove=slim_false;
		ishader->fcompiled=slim_true;;
		slim_handle_unlock(hshader);
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		shader=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hshader, slim_nil,SLIM_DOM712_IF_WebGLShader,slim_true);
		if (TDOMObj_IsNil(shader))
		{
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_free(hshader);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
       	TDOMObj_SetWebGLObjectValue(engine_class,shader,hshader);
        TScriptEngine_SetReturn_obj(in_engine,shader);
	}
	else
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
	}
	slim_handle_unlock(hWebGLInstanceID);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createShader()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_createTexture(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TDOMObj obj;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TWEBGLTexture*  iWebGLTexture;
	slim_handle hWebGLTexture=0;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
#endif
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_createTexture);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createTexture()"));
    SLIM_DP(("DOM712_Method_createTexture"));
#endif
    /*
       WebGLRenderingContext     retval = WebGLTexture, args = {}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_createTexture->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createTexture()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	hWebGLTexture=slim_handle_alloc(sizeof(TWEBGLTexture));
	if(!hWebGLTexture){
		TScriptEngine_SetMemoryError(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	obj=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLTexture, slim_nil,SLIM_DOM712_IF_WebGLTexture,slim_true);
	if (TDOMObj_IsNil(obj))
	{
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_free(hWebGLTexture);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glGenTextures(1,&iWebGLTexture->ftexture);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	iWebGLTexture->fisNPOT=slim_false;
	iWebGLTexture->fwidth=0;
	iWebGLTexture->fheight=0;
	iWebGLTexture->fformat=0;
	iWebGLTexture->ftype=0;
	iWebGLTexture->ftoRemove=slim_false;
	iWebGLTexture->fremoved=slim_false;
	iWebGLTexture->fuseCount=0;
	iWebGLTexture->fparent=hWebGLInstanceID;
	slim_handle_unlock(hWebGLTexture);
    TDOMObj_SetWebGLObjectValue(engine_class,obj,hWebGLTexture);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_obj(in_engine, obj);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createTexture()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_cullFace(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int mode;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_cullFace);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method cullFace()"));
    SLIM_DP(("DOM712_Method_cullFace"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long mode}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_cullFace->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "cullFace()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &mode)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glCullFace(mode);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "cullFace()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_deleteBuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    GLuint buffer;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
    TDOMBindClass *bind_class;
	slim_handle hWebGLInstanceID,hWebGLBufferInstance;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLBufferInstance* iWebGLBufferInstance;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_deleteBuffer);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteBuffer()"));
    SLIM_DP(("DOM712_Method_deleteBuffer"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {WebGLBuffer buffer}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_deleteBuffer->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteBuffer()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
    /*Get buffer value: */
	{
		TDOMString name;
		name=TDOMArgs_ToString(in_engine,in_argv,0);
		if (!name) {
            return;
		}
		if(String_ToUInt(TDOMString_Lock(name),name->fLength,&buffer))
		{
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			if(buffer==0 && (name->fLength==4))
			{
				TScriptEngine_SetReturn_void(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
	            return;
			}
		}
		else
		{
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
		}
	}

	err = TDOMArgs_GetDOMObjAfterToString(in_argv, 0,1, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);	
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	
	iftype = TDOMObj_GetInterface(engine_class, element_obj);

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (SLIM_DOM712_IF_WebGLBuffer!= iftype) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);	
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	hWebGLBufferInstance= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iWebGLBufferInstance=(TWEBGLBufferInstance*)slim_handle_lock(hWebGLBufferInstance);
	buffer=iWebGLBufferInstance->fbufferid;
	if(iWebGLBufferInstance->fparent!=hWebGLInstanceID)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		slim_handle_unlock(hWebGLInstanceID);
		slim_handle_unlock(hWebGLBufferInstance);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	slim_handle_unlock(hWebGLBufferInstance);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glDeleteBuffers(1,&buffer);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteBuffer()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_deleteFramebuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    GLuint frameBuffer;
    slim_int err;
	slim_handle hWebGLInstanceID,hWebGLframebuffer;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle parent;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_deleteFramebuffer);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteFramebuffer()"));
    SLIM_DP(("DOM712_Method_deleteFramebuffer"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {WebGLFramebuffer framebuffer}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_deleteFramebuffer->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteFramebuffer()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	/*Get buffer value: */
	err=GetFramebufferValue(in_engine,0,1,in_argv,&frameBuffer,slim_nil,slim_nil,slim_nil,&hWebGLframebuffer,&parent);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	if(err==SLIM_E_OK)
	{
		hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		if(hWebGLInstanceID!=parent)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glDeleteFramebuffers(1,&frameBuffer);
		if(hWebGLframebuffer)
		{
			TWEBGLFrmBuffInstance * iwebGLFramebuffer=(TWEBGLFrmBuffInstance*)slim_handle_lock(hWebGLframebuffer);
			if(iwebGLFramebuffer->ftexture)
			{
				unlockWebGLTexture(iwebGLFramebuffer->ftexture);
			}
			slim_handle_unlock(hWebGLframebuffer);
		}	
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		slim_handle_unlock(hWebGLInstanceID);
	}
    TScriptEngine_SetReturn_void(in_engine);
#else /* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteFramebuffer()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_deleteProgram(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int program;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
	slim_handle hWebGLInstanceID,hWebGLProgram;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLProgram* iWebGLProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_deleteProgram);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteProgram()"));
    SLIM_DP(("DOM712_Method_deleteProgram"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {WebGLProgram program}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_deleteProgram->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteProgram()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get program value: */
    err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	
	iftype = TDOMObj_GetInterface(engine_class, element_obj);

    if (SLIM_DOM712_IF_WebGLProgram!=iftype) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
    hWebGLProgram= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iWebGLProgram=(TWEBGLProgram*)slim_handle_lock(hWebGLProgram);
	program=iWebGLProgram->fprogram;
	slim_handle_unlock(hWebGLProgram);
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iWebGLInstanceID->fcurrentProgram==hWebGLProgram)
	{
		iWebGLProgram->ftoRemove=slim_true;
	}
	else
	{
		iWebGLProgram->fremoved=slim_true;
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glDeleteProgram(program);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}

	
	slim_handle_unlock(hWebGLInstanceID);

    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteProgram()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_deleteRenderbuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    GLuint renderBuffer;
    slim_int err;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle parent;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_deleteRenderbuffer);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteRenderbuffer()"));
    SLIM_DP(("DOM712_Method_deleteRenderbuffer"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {WebGLRenderbuffer renderbuffer}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_deleteRenderbuffer->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteRenderbuffer()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get renderbuffer value: */
	err=GetRenderBufferValue(in_engine,0,1,in_argv,&renderBuffer,slim_nil,slim_nil,slim_nil,&parent);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	else if (err==SLIM_E_OK)
	{

		hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		if(hWebGLInstanceID!=parent)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glDeleteRenderbuffers(1,&renderBuffer);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		slim_handle_unlock(hWebGLInstanceID);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteRenderbuffer()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_deleteShader(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int shader;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine); 
    TDOMObj element_obj;
    slim_int err;
	slim_handle hWebGLInstanceID,hshader;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLShader* ishader;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_deleteShader);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteShader()"));
    SLIM_DP(("DOM712_Method_deleteShader"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {WebGLShader shader}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_deleteShader->fArgs) {
	} else {
            SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteShader()");
	}
		
#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get shader value: */
    err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
     
    
    if (SLIM_DOM712_IF_WebGLShader!=TDOMObj_GetInterface(engine_class, element_obj)) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
    hshader= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	ishader=(TWEBGLShader*)slim_handle_lock(hshader);
	shader=ishader->fshader;
	if(iWebGLInstanceID->fcurrentProgram)
	{
		TWEBGLProgram* iprogram=slim_handle_lock(iWebGLInstanceID->fcurrentProgram);
					
		if(iprogram->fAScount)
		{
			slim_handle* shaders=slim_handle_lock(iprogram->fASList);
			slim_int i;
			TWEBGLShader* ishader;
			for(i=0;i<iprogram->fAScount;i++)
			{
				ishader=(TWEBGLShader*)slim_handle_lock(shaders[i]);
				if(ishader->fshader==shader)
				{
					ishader->ftoRemove=slim_true;
					TScriptEngine_SetReturn_void(in_engine);
					slim_handle_unlock(shaders[i]);
					slim_handle_unlock(iprogram->fASList);
					slim_handle_unlock(iWebGLInstanceID->fcurrentProgram);
					slim_handle_unlock(hshader);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				slim_handle_unlock(shaders[i]);
			}
			slim_handle_unlock(iprogram->fASList);
		}
		slim_handle_unlock(iWebGLInstanceID->fcurrentProgram);
	}
	ishader->fremoved=slim_true;
	slim_handle_unlock(hshader);
    
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glDeleteShader(shader);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteShader()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_deleteTexture(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    GLuint texture;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLTexture*  iWebGLTexture;
	slim_handle hWebGLTexture;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_deleteTexture);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteTexture()"));
    SLIM_DP(("DOM712_Method_deleteTexture"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {WebGLTexture texture}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_deleteTexture->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteTexture()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get texture value: */
    err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
	}
    
    iftype = TDOMObj_GetInterface(engine_class, element_obj);

   
    if (SLIM_DOM712_IF_WebGLTexture!=iftype) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
	}
    hWebGLTexture= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);
	texture=iWebGLTexture->ftexture;
	if(iWebGLTexture->fuseCount)
	{
		iWebGLTexture->ftoRemove=slim_true;
	}
	else
	{
		hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
		iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glDeleteTextures(1,&texture);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		slim_handle_unlock(hWebGLInstanceID);
		iWebGLTexture->fremoved=slim_true;
	}
	slim_handle_unlock(hWebGLTexture);
    
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteTexture()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_depthFunc(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int func;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_depthFunc);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method depthFunc()"));
    SLIM_DP(("DOM712_Method_depthFunc"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long func}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_depthFunc->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "depthFunc()");
		}
#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &func)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glDepthFunc(func);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);

    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "depthFunc()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_depthMask(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    GLboolean flag;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_depthMask);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method depthMask()"));
    SLIM_DP(("DOM712_Method_depthMask"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {boolean flag}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_depthMask->fArgs) {
	} 
	else {
            SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "depthMask()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    flag=TDOMArgs_ToBoolean(in_engine, in_argv, 0);
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glDepthMask(flag);	
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif	
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "depthMask()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_depthRange(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_double zNear,zFar;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_depthRange);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method depthRange()"));
    SLIM_DP(("DOM712_Method_depthRange"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {float zNear,  float zFar}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_depthRange->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "depthRange()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &zNear, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &zFar, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(zNear>zFar)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
	}
	else
	{
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glDepthRangef((slim_float) zNear,(slim_float) zFar);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
	}
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "depthRange()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_detachShader(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int program;
	slim_int shader;
	slim_handle hWebGLInstanceID,hprogram;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int err,err2;
	slim_handle parent;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_detachShader);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method detachShader()"));
	SLIM_DP(("DOM712_Method_detachShader"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {WebGLProgram program,  WebGLShader shader}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_detachShader->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "detachShader()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	/*Get Program value: */
	err=GetProgramValue(in_engine,0,2,in_argv,&hprogram);
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	/*Get shader value: */
	err2=GetShaderValue(in_engine,1,3,in_argv,&shader,slim_nil,&parent,slim_nil);
	if(err2==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err2==SLIM_E_NOTSUPPORTED)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	else if (err==err2 && err==SLIM_E_OK)
    {
		if(hprogram)
		{
			TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
			if(hWebGLInstanceID!=parent || iprogram->fparent!=parent)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			if(iprogram->fAScount)
			{
				slim_handle* shaders=slim_handle_lock(iprogram->fASList);
				slim_int i;
				slim_int remIndex=-1;
				slim_handle newShaderList;
				slim_handle* newShaders;
				TWEBGLShader* ishader;
				for(i=0;i<iprogram->fAScount;i++)
				{
					ishader=(TWEBGLShader*)slim_handle_lock(shaders[i]);
					if(ishader->fshader==shader)
					{
						remIndex=i;
						if(ishader->ftoRemove)
						{	
							glDeleteShader(shader);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
							checkError();
#endif
							ishader->ftoRemove=slim_false;
							ishader->fremoved=slim_true;
						}
						break;
					}
					slim_handle_unlock(shaders[i]);
				}
				if(remIndex!=-1)
				{
					if(iprogram->fAAcount==1)
					{
						slim_handle_unlock(iprogram->fASList);
						slim_handle_free(iprogram->fASList);
						iprogram->fAScount=0;
					}
					else if(iprogram->fAScount-1==remIndex)
					{
						iprogram->fAScount-=1;
						slim_handle_unlock(iprogram->fASList);
					}
					else
					{
						newShaderList=slim_handle_alloc(sizeof(slim_handle)*(iprogram->fAScount-1));
						if(!newShaderList){
							TScriptEngine_SetMemoryError(in_engine);
							slim_handle_unlock(hprogram);
							slim_handle_unlock(hWebGLInstanceID);
							return;
						}
						newShaders=slim_handle_lock(newShaderList);
						slim_memcpy(newShaders,shaders,sizeof(slim_handle)*remIndex);
						slim_memcpy(&newShaders[remIndex],&shaders[remIndex+1],(iprogram->fAScount-remIndex-1)*sizeof(slim_handle));
						iprogram->fAScount-=1;
						slim_handle_unlock(newShaderList);
						slim_handle_unlock(iprogram->fASList);
						slim_handle_free(iprogram->fASList);
						iprogram->fASList=newShaderList;
					}
				}
				else
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(hprogram);
					slim_handle_unlock(hWebGLInstanceID);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
			}
			program=iprogram->fprogram;
			slim_handle_unlock(hprogram);
		}
		else program=0;
		glDetachShader(program,shader);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		slim_handle_unlock(hWebGLInstanceID);
	}
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "detachShader()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_disable(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int cap;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_disable);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method disable()"));
    SLIM_DP(("DOM712_Method_disable"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long cap}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_disable->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "disable()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &cap)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch(cap){
	case WEBGL_BLEND:
	case WEBGL_CULL_FACE:
	case WEBGL_DEPTH_TEST:
	case WEBGL_DITHER:
	case WEBGL_POLYGON_OFFSET_FILL:
	case WEBGL_SAMPLE_ALPHA_TO_COVERAGE:
	case WEBGL_SAMPLE_COVERAGE:
	case WEBGL_SCISSOR_TEST:
	case WEBGL_STENCIL_TEST:
		break;
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glDisable(cap);
	
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "disable()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_disableVertexAttribArray(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int index;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLVertex* vertextab;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_disableVertexAttribArray);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method disableVertexAttribArray()"));
    SLIM_DP(("DOM712_Method_disableVertexAttribArray"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long index}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_disableVertexAttribArray->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "disableVertexAttribArray()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	if(index>15)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);			
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	vertextab=(TWEBGLVertex*)slim_handle_lock(iWebGLInstanceID->fvertexBufferPointer);
	vertextab[index].fenabled=slim_false;
	if(iWebGLInstanceID->fcurrentProgram)
	{
		TWEBGLProgram* iprogram=slim_handle_lock(iWebGLInstanceID->fcurrentProgram);
		slim_int i;
		slim_int remIndex=-1;
		slim_int* iAAList=slim_handle_lock(iprogram->fAAList);
		for(i=0;i<iprogram->fAAcount;i++)
		{
			if(iAAList[i]==index)
			{
				remIndex=i;
				break;
			}
		}
		if(remIndex!=-1)
		{
			if(iprogram->fAAcount)
			{
				if(iprogram->fAAcount==1)
				{
					slim_handle_unlock(iprogram->fAAList);
					slim_handle_free(iprogram->fAAList);
					iprogram->fAAcount=0;
				}
				else if(iprogram->fAAcount-1==remIndex)
				{
					iprogram->fAAcount-=1;
					slim_handle_unlock(iprogram->fAAList);
				}
				else
				{
					slim_handle newHandle;
					slim_int* inewList;

					newHandle=slim_handle_alloc(sizeof(slim_int)*(iprogram->fAAcount-1));
					if(!newHandle){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
						slim_handle_unlock(iWebGLInstanceID->fcurrentProgram);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_unlock(iprogram->fAAList);
						return;
					}
					inewList=(slim_int*)slim_handle_lock(newHandle);
					slim_memcpy(inewList,iAAList,(remIndex)*sizeof(slim_int));
					slim_memcpy(&inewList[remIndex],&iAAList[remIndex+1],(iprogram->fAAcount-remIndex-1)*sizeof(slim_int));
					iprogram->fAAcount-=1;
					slim_handle_unlock(iprogram->fAAList);
					slim_handle_free(iprogram->fAAList);
					iprogram->fAAList=newHandle;
					slim_handle_unlock(newHandle);
				}
			}
		}
		slim_handle_unlock(iWebGLInstanceID->fcurrentProgram);
	}
	slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glDisableVertexAttribArray(index);	
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "disableVertexAttribArray()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_drawArrays(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int mode,first,count;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLVertex* vertextab;
	slim_int i,maxAllowedCount=-1;
	slim_bool finite;
	slim_double countf;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_drawArrays);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method drawArrays()"));
	SLIM_DP(("DOM712_Method_drawArrays"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {unsigned long mode,  long first,  long count}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_drawArrays->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "drawArrays()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &mode)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &first)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &countf,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	count=(slim_int)countf;
	if(count!=countf)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(iWebGLInstanceID->fframeInvalidOp)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_FRAMEBUFFER_OPERATION);
        TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(count<0 || first<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
                return;
	}
	if(mode<0 || mode > 6)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if(count==0)
	{
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if(!iWebGLInstanceID->fcurrentArrayBuffer)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	{
		TWEBGLBufferInstance* buffer=slim_handle_lock(iWebGLInstanceID->fcurrentArrayBuffer);
		if(buffer->farray)
		{
			WebGLArrayInfo * info=slim_handle_lock(buffer->farray);
			if(info->fbyteLength==0 || info->fbyteLength<=info->fbyteOffset)
			{
				slim_handle_unlock(buffer->farray);
				slim_handle_unlock(iWebGLInstanceID->fcurrentArrayBuffer);
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				TScriptEngine_SetReturn_void(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
			
			slim_handle_unlock(buffer->farray);
		}
		else
		{
			slim_handle_unlock(iWebGLInstanceID->fcurrentArrayBuffer);
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		slim_handle_unlock(iWebGLInstanceID->fcurrentArrayBuffer);
	}
	vertextab=(TWEBGLVertex*)slim_handle_lock(iWebGLInstanceID->fvertexBufferPointer);
	{
		TWEBGLProgram* iprogram;
		slim_int* iAAList;
		if(iWebGLInstanceID->fcurrentProgram)
		{
			iprogram=slim_handle_lock(iWebGLInstanceID->fcurrentProgram);
			iAAList=(slim_int*)slim_handle_lock(iprogram->fAAList);
			for(i=0;i<iprogram->fAAcount;i++)
			{	
				if(vertextab[iAAList[i]].fenabled)
				{	
					if(vertextab[iAAList[i]].fbind)
					{
						TWEBGLBufferInstance* buffer=(TWEBGLBufferInstance*)slim_handle_lock(vertextab[iAAList[i]].fbind);
						if( (buffer->fsize-vertextab[iAAList[i]].foffset)<vertextab[iAAList[i]].fsize)
						{
							maxAllowedCount=0;
						}
						else
						{
							slim_int tmp=((buffer->fsize-vertextab[iAAList[i]].foffset-vertextab[iAAList[i]].fsize)/vertextab[iAAList[i]].fstride)+1;
							if (maxAllowedCount == -1 || maxAllowedCount > tmp)
								maxAllowedCount = tmp;
						}
						if(count>(count+first) || first>(count+first) || (count+first)>maxAllowedCount || count>maxAllowedCount || first>maxAllowedCount)
						{
							webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
							slim_handle_unlock(hWebGLInstanceID);
							TScriptEngine_SetReturn_void(in_engine);
							return;
						}
						slim_handle_unlock(vertextab[iAAList[i]].fbind);
					}
					else
					{
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
						slim_handle_unlock(hWebGLInstanceID);
						TScriptEngine_SetReturn_void(in_engine);
						slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
						return;
					}
				}
			}
			for(i=0;i<16;i++)
			{	
				if(vertextab[i].fenabled)
				{	
					if(!vertextab[i].fbind)
					{
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
						slim_handle_unlock(hWebGLInstanceID);
						TScriptEngine_SetReturn_void(in_engine);
						slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
						return;
					}
				}
			}
		}
		slim_handle_unlock(iprogram->fAAList);
		slim_handle_unlock(iWebGLInstanceID->fcurrentProgram);
	}
	slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
    webGLdrawArraysPeer(iWebGLInstanceID,mode,first,count);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "drawArrays()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_drawElements(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int mode,count,type,offset;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLVertex* vertextab;
	slim_int i,typeSize=0;
	TWEBGLBufferInstance* bindBuffer;
	slim_int maxVal=0;
	slim_int maxAllowedCount=-1;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_drawElements);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method drawElements()"));
    SLIM_DP(("DOM712_Method_drawElements"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long mode,  long count,  unsigned long type,  long offset}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_drawElements->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "drawElements()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &mode)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &count)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &offset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
    iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	if(iWebGLInstanceID->fframeInvalidOp)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_FRAMEBUFFER_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(offset<0 || count<0)
    { 
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if( !iWebGLInstanceID->anybuffer&WEBGL_ELEMENT_ARRAY_BUFFER_BINDED)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(!iWebGLInstanceID->fcurrentElementBuffer)
	{	
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	
	bindBuffer=(TWEBGLBufferInstance*)slim_handle_lock(iWebGLInstanceID->fcurrentElementBuffer);
	if(type==WEBGL_UNSIGNED_BYTE && bindBuffer->farray)
	{
		WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(bindBuffer->farray);
		slim_byte* array=(slim_byte*)slim_handle_lock(info->farray);
		array+=info->fbyteOffset;
			typeSize=1;
		if(offset>info->fbyteLength || count>info->fbyteLength-offset)
				maxVal=-1;
		else
			for(i=offset;i<info->fcount && i<(count+offset);i++)
			{
				if(maxVal<array[i])
					maxVal=array[i];
			}			
		slim_handle_unlock(info->farray);
		slim_handle_unlock(bindBuffer->farray);
	}
	else if(type==WEBGL_UNSIGNED_SHORT && bindBuffer->farray)
	{
		if(offset%2)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		else
		{
			WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(bindBuffer->farray);
			slim_half* array=(slim_half*)slim_handle_lock(info->farray);
			slim_int n=(info->fbyteLength)/2;
			array+=info->fbyteOffset;
			typeSize=2;

			if(offset/2>n|| count>n-offset/2)
				maxVal=-1;
			else
				for(i=offset/2;i<info->fcount && i<(count+offset/2);i++)
				{
					if(maxVal<array[i])
						maxVal=array[i];
				}
			slim_handle_unlock(info->farray);
			slim_handle_unlock(bindBuffer->farray);
		}
	}
	else
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		slim_handle_unlock(iWebGLInstanceID->fcurrentElementBuffer);
		return;
	}	
	slim_handle_unlock(iWebGLInstanceID->fcurrentElementBuffer);

	if(maxVal==-1)
	{
		if(count)
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	maxVal+=1;
	vertextab=(TWEBGLVertex*)slim_handle_lock(iWebGLInstanceID->fvertexBufferPointer);
	{
		/*TWEBGLBufferInstance* buffer2=slim_handle_lock(iWebGLInstanceID->fcurrentElementBuffer);
		WebGLArrayInfo * info=slim_handle_lock(buffer2->farray);*/
		TWEBGLProgram* iprogram;
		slim_int* iAAList;
		if(iWebGLInstanceID->fcurrentProgram)
		{
			iprogram=slim_handle_lock(iWebGLInstanceID->fcurrentProgram);
			iAAList=(slim_int*)slim_handle_lock(iprogram->fAAList);
			for(i=0;i<iprogram->fAAcount;i++)
			{	
				if(vertextab[iAAList[i]].fenabled)
				{	
					if(vertextab[iAAList[i]].fbind)
					{
						TWEBGLBufferInstance* buffer=(TWEBGLBufferInstance*)slim_handle_lock(vertextab[iAAList[i]].fbind);
						if( (buffer->fsize-vertextab[iAAList[i]].foffset)<vertextab[iAAList[i]].fsize)
						{
							maxAllowedCount=0;
						}
						else
						{
							slim_int tmp=((buffer->fsize-vertextab[iAAList[i]].foffset-vertextab[iAAList[i]].fsize)/vertextab[iAAList[i]].fstride)+1;
							if (maxAllowedCount == -1 || maxAllowedCount > tmp)
								maxAllowedCount = tmp;
						}
						if(maxVal>maxAllowedCount)
						{
							webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
							TScriptEngine_SetReturn_void(in_engine);
							slim_handle_lock(vertextab[iAAList[i]].fbind);
							slim_handle_unlock(iWebGLInstanceID->fcurrentProgram);
							slim_handle_unlock(iprogram->fAAList);
							slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
							slim_handle_unlock(hWebGLInstanceID);
						
							return;
						}
						slim_handle_unlock(vertextab[iAAList[i]].fbind);
					}
					else
					{
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
						TScriptEngine_SetReturn_void(in_engine);
						slim_handle_unlock(iWebGLInstanceID->fcurrentProgram);
						slim_handle_unlock(iprogram->fAAList);
						slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
				}
			}
			for(i=0;i<16;i++)
			{	
				if(vertextab[i].fenabled)
				{	
					if(!vertextab[i].fbind)
					{
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
						TScriptEngine_SetReturn_void(in_engine);
						slim_handle_unlock(iWebGLInstanceID->fcurrentProgram);
						slim_handle_unlock(iprogram->fAAList);
						slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
			/*		else
					{
						slim_int size;
						slim_int max=(info->fbyteLength-info->fbyteOffset)/vertextab[i].ftypeSize;
						size=vertextab[i].fsize/vertextab[i].ftypeSize;
						if(max<count || max<offset || max<count*size || max<offset || max<count*size+offset)
						{
							webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
							slim_handle_unlock(hWebGLInstanceID);
							TScriptEngine_SetReturn_void(in_engine);
							slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
							return;
						}
					}*/
				}
			}
		}
		slim_handle_unlock(iprogram->fAAList);
		slim_handle_unlock(iWebGLInstanceID->fcurrentProgram);
	}
	slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
	if((mode==WEBGL_POINTS || mode==WEBGL_LINE_STRIP || mode== WEBGL_LINE_LOOP || mode==WEBGL_LINES || mode==WEBGL_TRIANGLE_STRIP || mode==WEBGL_TRIANGLE_FAN || mode==WEBGL_TRIANGLES) 
		&& (type==WEBGL_UNSIGNED_BYTE || type==WEBGL_UNSIGNED_SHORT))
	{
		webGLdrawElementsPeer(iWebGLInstanceID,mode,count,type, offset);
       	TScriptEngine_SetReturn_void(in_engine);

	}
	else
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_long(in_engine,WEBGL_INVALID_ENUM);
    }
	slim_handle_unlock(hWebGLInstanceID);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "drawElements()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_enable(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int cap;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_enable);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method enable()"));
    SLIM_DP(("DOM712_Method_enable"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long cap}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_enable->fArgs) {
	} else {
            SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "enable()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &cap)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch(cap){
	case WEBGL_BLEND:
	case WEBGL_CULL_FACE:
	case WEBGL_DEPTH_TEST:
	case WEBGL_DITHER:
	case WEBGL_POLYGON_OFFSET_FILL:
	case WEBGL_SAMPLE_ALPHA_TO_COVERAGE:
	case WEBGL_SAMPLE_COVERAGE:
	case WEBGL_SCISSOR_TEST:
	case WEBGL_STENCIL_TEST:
		break;
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glEnable(cap);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "enable()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_enableVertexAttribArray(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int index;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLVertex* vertextab;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_enableVertexAttribArray);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method enableVertexAttribArray()"));
    SLIM_DP(("DOM712_Method_enableVertexAttribArray"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long index}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_enableVertexAttribArray->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "enableVertexAttribArray()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}	
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(index>15)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);			
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	vertextab=(TWEBGLVertex*)slim_handle_lock(iWebGLInstanceID->fvertexBufferPointer);
	vertextab[index].fenabled=slim_true;
	slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glEnableVertexAttribArray(index);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "enableVertexAttribArray()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_finish(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_finish);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method finish()"));
    SLIM_DP(("DOM712_Method_finish"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_finish->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "finish()");
	}
	
#ifdef SLIM_CONFIG_USE_WEBGL
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glFinish();
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "finish()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_flush(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
		slim_handle hWebGLInstanceID;
		TWEBGLinstanceID* iWebGLInstanceID;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_flush);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method flush()"));
    SLIM_DP(("DOM712_Method_flush"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_flush->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "flush()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glFlush();
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "flush()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_framebufferRenderbuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target,attachment,renderbuffertarget;
	GLuint renderbuffer;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle parent;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_framebufferRenderbuffer);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method framebufferRenderbuffer()"));
    SLIM_DP(("DOM712_Method_framebufferRenderbuffer"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long target,  unsigned long attachment, unsigned long renderbuffertarget, WebGLRenderbuffer renderbuffer}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_framebufferRenderbuffer->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "framebufferRenderbuffer()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
            return;
	}
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &attachment)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
            return;
	}
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &renderbuffertarget)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
            return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(target!=WEBGL_FRAMEBUFFER || renderbuffertarget!=WEBGL_RENDERBUFFER || !(attachment==WEBGL_COLOR_ATTACHMENT0 || attachment==WEBGL_DEPTH_ATTACHMENT || attachment==WEBGL_STENCIL_ATTACHMENT || attachment==WEBGL_DEPTH_STENCIL_ATTACHMENT))
    {
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
	}
    else
    {
		slim_handle hWebGLRenderInstance;
		slim_int err=GetRenderBufferValue(in_engine,3,4,in_argv,&renderbuffer,slim_nil,slim_nil,&hWebGLRenderInstance,&parent);
		if(err==SLIM_E_EXCEPTION)
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			slim_handle_unlock(hWebGLInstanceID);
            return;
		}
		if(err==SLIM_E_NOTSUPPORTED)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
            return;
		}
		if(hWebGLRenderInstance)
		{
			TWEBGLRnrBuffInstance* iWebGLRenderInstance;
			if(hWebGLInstanceID!=parent)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			iWebGLRenderInstance=(TWEBGLRnrBuffInstance*)slim_handle_lock(hWebGLRenderInstance);
			if( (iWebGLRenderInstance->finternalFormat==WEBGL_DEPTH_COMPONENT16 && attachment!=WEBGL_DEPTH_ATTACHMENT) ||
				(iWebGLRenderInstance->finternalFormat==WEBGL_STENCIL_INDEX8 && attachment!=WEBGL_STENCIL_ATTACHMENT)  ||
				(iWebGLRenderInstance->finternalFormat==WEBGL_DEPTH_STENCIL && attachment!=WEBGL_DEPTH_STENCIL_ATTACHMENT) )
			{
				iWebGLInstanceID->fframeInvalidOp=WEBGL_FRAMEBUFFER_UNSUPPORTED;
				TScriptEngine_SetReturn_void(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hWebGLRenderInstance);
				return;
			}

			if(iWebGLInstanceID->fCurrentFramebuffer)
			{
				TWEBGLFrmBuffInstance* iWebGLFramebuffer;
				iWebGLFramebuffer=(TWEBGLFrmBuffInstance*)slim_handle_lock(iWebGLInstanceID->fCurrentFramebuffer);
				if( (attachment==WEBGL_DEPTH_ATTACHMENT && (iWebGLFramebuffer->fdepthStencilAtt || iWebGLFramebuffer->fstencilAtt)) ||
					(attachment==WEBGL_STENCIL_ATTACHMENT && (iWebGLFramebuffer->fdepthStencilAtt || iWebGLFramebuffer->fdepthAtt)) ||
					(attachment==WEBGL_DEPTH_STENCIL_ATTACHMENT && (iWebGLFramebuffer->fstencilAtt || iWebGLFramebuffer->fdepthAtt)) )
				{
					iWebGLInstanceID->fframeInvalidOp=WEBGL_FRAMEBUFFER_UNSUPPORTED;
					TScriptEngine_SetReturn_void(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					slim_handle_unlock(hWebGLRenderInstance);
					slim_handle_unlock(iWebGLInstanceID->fCurrentFramebuffer);
					return;
				}
				if(attachment==WEBGL_DEPTH_ATTACHMENT)
					iWebGLFramebuffer->fdepthAtt=attachment;
				else if(attachment==WEBGL_STENCIL_ATTACHMENT)
					iWebGLFramebuffer->fstencilAtt=attachment;
				else if(attachment==WEBGL_DEPTH_STENCIL_ATTACHMENT)
					iWebGLFramebuffer->fdepthStencilAtt=attachment;
				slim_handle_unlock(iWebGLInstanceID->fCurrentFramebuffer);
			}
			iWebGLInstanceID->fframeInvalidOp=0;
			iWebGLRenderInstance->fattachment=attachment;
			slim_handle_unlock(hWebGLRenderInstance);
		}
		if(iWebGLInstanceID->framebuffer && iWebGLInstanceID->framebuffer!=iWebGLInstanceID->fdestFramebuffer)
		{
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glFramebufferRenderbuffer(target,attachment,renderbuffertarget,renderbuffer);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif

		}
		else
		{
			iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
		}
	}
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "framebufferRenderbuffer()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}

void
DOM712_Method_framebufferTexture2D(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target,attachment,textarget,level;
	GLuint texture;
	slim_handle hWebGLInstanceID,hWebGLTexture;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_framebufferTexture2D);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method framebufferTexture2D()"));
    SLIM_DP(("DOM712_Method_framebufferTexture2D"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long target,  unsigned long attachment,  unsigned long textarget, WebGLTexture texture,  long level}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_framebufferTexture2D->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "framebufferTexture2D()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &attachment)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &textarget)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &level)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(target!=WEBGL_FRAMEBUFFER || !(attachment==WEBGL_COLOR_ATTACHMENT0 || attachment==WEBGL_DEPTH_ATTACHMENT || attachment==WEBGL_STENCIL_ATTACHMENT ))
        {
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		}
		else if(level!=0)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
        else
        {
			slim_handle parent;
			slim_int err=GetTextureValue(in_engine,3,5,in_argv,&texture,&hWebGLTexture,&parent);
			
			if(err==SLIM_E_EXCEPTION)
			{
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
			if(err==SLIM_E_NOTSUPPORTED || hWebGLInstanceID!=parent)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			if(iWebGLInstanceID->fCurrentFramebuffer)
			{
				
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				if(hWebGLTexture)
				{
					TWEBGLFrmBuffInstance * iwebGLFramebuffer=slim_handle_lock(iWebGLInstanceID->fCurrentFramebuffer);
					if(iwebGLFramebuffer->ftexture !=hWebGLTexture)
					{
						if(lockWebGLTexture(hWebGLTexture))
						{
							if(iwebGLFramebuffer->ftexture)
							{
								unlockWebGLTexture(iwebGLFramebuffer->ftexture);
							}
							iwebGLFramebuffer->ftexture=hWebGLTexture;
						}
						else
						{
							webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
							slim_handle_unlock(iWebGLInstanceID->fCurrentFramebuffer);
							goto end;
						}
					}
					slim_handle_unlock(iWebGLInstanceID->fCurrentFramebuffer);
				}
				glFramebufferTexture2D(target,attachment,textarget,texture,level);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
			}
			else
			{
				iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
			}

		}
end:
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "framebufferTexture2D()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_frontFace(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int mode;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_frontFace);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method frontFace()"));
    SLIM_DP(("DOM712_Method_frontFace"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long mode}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_frontFace->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "frontFace()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &mode)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glFrontFace(mode);	
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "frontFace()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_generateMipmap(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target;
	slim_handle hWebGLInstanceID,hWebGLTexture=0;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLTexture* iWebGLTexture;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_generateMipmap);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method generateMipmap()"));
    SLIM_DP(("DOM712_Method_generateMipmap"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long target}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_generateMipmap->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "generateMipmap()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch(target)
	{
		case WEBGL_TEXTURE_2D:
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTexture2D);
			hWebGLTexture=textures[iWebGLInstanceID->factiveTexture];
			slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
		}
		break;
		case WEBGL_TEXTURE_CUBE_MAP:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_X:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Y:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Z:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_X:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Y:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Z:
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
			hWebGLTexture=textures[iWebGLInstanceID->factiveTexture];
			slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
		}
		break;
		default:
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
	}
	if(hWebGLTexture)
	{
		iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);

		if(iWebGLTexture->fisNPOT)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		}
		else
		{
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glGenerateMipmap(target);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
		}
		slim_handle_unlock(hWebGLTexture);
	}
	else
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
	}
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "generateMipmap()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}

#if 0
void
DOM712_Method_get(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int index;
    slim_int iftype;
    slim_handle harray,harrayinfo;
    WebGLArrayInfo* arrayInfo;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMBindClass *bind_class;
    TDOMValue out_val;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_get);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method get()"));
    SLIM_DP(("DOM712_Method_get"));
#endif
    /*
       Int8Array                 retval = char, args = {in unsigned long index}, exceptions = {}
       Uint8Array                retval = unsignedchar, args = {in unsigned long index}, exceptions = {}
       Int16Array                retval = short, args = {in unsigned long index}, exceptions = {}
       Uint16Array               retval = unsignedshort, args = {in unsigned long index}, exceptions = {}
       Int32Array                retval = long, args = {in unsigned long index}, exceptions = {}
       Uint32Array               retval = omittablegetterunsignedlong, args = {in unsigned long index}, exceptions = {}
       Float32Array              retval = float, args = {in unsigned long index}, exceptions = {}
       Float64Array              retval = omittablegetterdouble, args = {in unsigned long index}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_get->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "get()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
            return;
	}

    iftype = TDOMObj_GetInterface(engine_class, in_obj);
    bind_class = TScriptEngineClass_GetBindClass(engine_class);
    if (!DOMBind_IsInherit(bind_class,SLIM_DOM712_IF_ArrayBufferView,iftype)) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
    harrayinfo=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
    arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
	
    if (iftype==SLIM_DOM712_IF_Int8Array)
    {
        slim_tiny * array;
        harray=arrayInfo->farray;
        if(arrayInfo->fcount>index)
        {
            array=(slim_tiny*)slim_handle_lock(harray);
            array+=arrayInfo->fbyteOffset;
            TDOMValue_SetInt(in_engine, &out_val,(slim_tiny) array[index]);
            slim_handle_unlock(harray);

		}
	}
    else if(iftype==SLIM_DOM712_IF_Uint8Array)
    {
        slim_byte * array;
        harray=arrayInfo->farray;
        if(arrayInfo->fcount>index)
        {
            array=(slim_byte*)slim_handle_lock(harray);
            array+=arrayInfo->fbyteOffset;
            TDOMValue_SetInt(in_engine, &out_val,(slim_byte) array[index]);
            slim_handle_unlock(harray);
		}
	}
    else if(iftype==SLIM_DOM712_IF_Int16Array)
    {
        slim_short * array;
        harray=arrayInfo->farray;
        if(arrayInfo->fcount>index)
        {
            array=(slim_short*)slim_handle_lock(harray);
            array+=arrayInfo->fbyteOffset;
            TDOMValue_SetInt(in_engine, &out_val,(slim_short) array[index]);
            slim_handle_unlock(harray);
		}
	}
	else if(iftype==SLIM_DOM712_IF_Uint16Array)
	{
		slim_half * array;
		harray=arrayInfo->farray;
		if(arrayInfo->fcount>index)
		{
			array=(slim_half*)slim_handle_lock(harray);
			array+=arrayInfo->fbyteOffset;
			TDOMValue_SetInt(in_engine, &out_val,(slim_half) array[index]);
			slim_handle_unlock(harray);
		}
	}
    else if(iftype==SLIM_DOM712_IF_Int32Array)
    {
            slim_int * array;
            harray=arrayInfo->farray;
            if(arrayInfo->fcount>index)
            {
                array=(slim_int*)slim_handle_lock(harray);
                array+=arrayInfo->fbyteOffset;
                TDOMValue_SetInt(in_engine, &out_val,(slim_int) array[index]);
                slim_handle_unlock(harray);

		}
	}
    else if(iftype==SLIM_DOM712_IF_Uint32Array)
    {
        slim_word * array;
        harray=arrayInfo->farray;
        if(arrayInfo->fcount>index)
        {
            array=(slim_word*)slim_handle_lock(harray);
            array+=arrayInfo->fbyteOffset;
            TDOMValue_SetInt(in_engine, &out_val,(slim_word) array[index]);
            slim_handle_unlock(harray);
		}
	}
	else if(iftype==SLIM_DOM712_IF_Float32Array)
	{
		slim_float * array;
		harray=arrayInfo->farray;
		if(arrayInfo->fcount>index)
		{
			array=(slim_float*)slim_handle_lock(harray);
			array+=arrayInfo->fbyteOffset;
			TDOMValue_SetDouble(in_engine, &out_val,(slim_float) array[index]);
			slim_handle_unlock(harray);
		}
	}
	else if(iftype==SLIM_DOM712_IF_Float64Array)
	{
		slim_double * array;
		harray=arrayInfo->farray;
		if(arrayInfo->fcount>index)
		{
			array=(slim_double*)slim_handle_lock(harray);
			array+=arrayInfo->fbyteOffset;
			TDOMValue_SetDouble(in_engine, &out_val,(slim_double) array[index]);
			slim_handle_unlock(harray);
		}
	}
    slim_handle_unlock(harrayinfo);
    TScriptEngine_SetReturn_value(in_engine,&out_val);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "get()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif	/* SLIM_CONFIG_USE_WEBGL */
}
#endif

void
DOM712_Method_getActiveAttrib(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index,len=0;
	GLuint program,type;
	GLint size;
	TDOMString val;
	slim_handle hWebGLInstanceID,hWebGLActiveInfo;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLActiveInfo* iWebGLActiveInfo;
	slim_handle hstr,hprogram;
	slim_char* str;
	TDOMObj activeInfo;
	slim_int err;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getActiveAttrib);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getActiveAttrib()"));
    SLIM_DP(("DOM712_Method_getActiveAttrib"));
#endif
	/*
       WebGLRenderingContext     retval = WebGLActiveInfo, args = {WebGLProgram program,  unsigned long index}, exceptions = {}
    */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getActiveAttrib->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getActiveAttrib()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(index<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
                return;
	}
        /*Get Program value: */
	err=GetProgramValue(in_engine,0,2,in_argv,&hprogram);
	if(err==SLIM_E_EXCEPTION)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(err==SLIM_E_NOTSUPPORTED)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		 return;
	}
	if(hprogram)
	{
		TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
		program=iprogram->fprogram;
		if(iprogram->fparent!=hWebGLInstanceID)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_unlock(hWebGLInstanceID);		 
			slim_handle_unlock(hprogram);
			return;
		}
		slim_handle_unlock(hprogram);
	}
	else program=0;
	if(err==SLIM_E_OK)
	{
        TDOMBindClass *bind_class;
		slim_pix window_pix;

		slim_int count;
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetProgramiv(program,WEBGL_ACTIVE_ATTRIBUTES,&count);
		if(count<index || count==index)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
                return;
		}
		glGetProgramiv(program,WEBGL_ACTIVE_ATTRIBUTE_MAX_LENGTH,&len);
		hstr=slim_handle_alloc(sizeof(slim_char)*len);
		if(!hstr){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		str=(slim_char*)slim_handle_lock(hstr);
		if(len>0)
		{
			glGetActiveAttrib(program,(GLuint)index,len,slim_nil,&size,&type,(GLchar*)str);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif	
		}		
		val=DOMString_NewSS(str,String_length(str));
		slim_handle_unlock(hstr);
		slim_handle_free(hstr);
		hWebGLActiveInfo=slim_handle_alloc(sizeof(TWEBGLActiveInfo));
		if(!hWebGLActiveInfo){
			TDOMString_Delete(val);
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}

        bind_class = TScriptEngineClass_GetBindClass(engine_class);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

		activeInfo=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLActiveInfo, slim_nil,SLIM_DOM712_IF_WebGLActiveInfo,slim_true);
		if (TDOMObj_IsNil(activeInfo))
		{
			TDOMString_Delete(val);
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_free(hWebGLActiveInfo);
			slim_handle_unlock(hWebGLInstanceID);
                return;
		}
		iWebGLActiveInfo=(TWEBGLActiveInfo*)slim_handle_lock(hWebGLActiveInfo);
		iWebGLActiveInfo->fname=val;
		iWebGLActiveInfo->fsize=size;
		iWebGLActiveInfo->ftype=type;
		slim_handle_unlock(hWebGLActiveInfo);
		TDOMObj_SetWebGLObjectValue(engine_class,activeInfo,(slim_handle) hWebGLActiveInfo);
		TScriptEngine_SetReturn_obj(in_engine,activeInfo);
	}
	else
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
	}
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getActiveAttrib()");
    TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getActiveUniform(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int index,maxLen;
	GLuint program;
    TDOMString val;
    slim_char* val_str;
    slim_handle strhandle,hprogram;
    TDOMObj activeInfo;
    GLuint type;
	GLint size;
	slim_handle hWebGLInstanceID,hWebGLActiveInfo;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLActiveInfo* iWebGLActiveInfo;
	slim_int err,length;
	TScriptEngineClass * engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_getActiveUniform);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getActiveUniform()"));
    SLIM_DP(("DOM712_Method_getActiveUniform"));
#endif
    /*
       WebGLRenderingContext     retval = WebGLActiveInfo, args = {WebGLProgram program,  unsigned long index}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getActiveUniform->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getActiveUniform()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get Program value: */
	err=GetProgramValue(in_engine,0,2,in_argv,&hprogram);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{
		hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
		iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(index<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(hprogram)
	{
		TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
		program=iprogram->fprogram;
		if(iprogram->fparent!=hWebGLInstanceID)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_unlock(hWebGLInstanceID);		 
			slim_handle_unlock(hprogram);
			return;
		}
		slim_handle_unlock(hprogram);
	}
		else program=0;
	if(err==SLIM_E_OK)
	{
		TDOMBindClass *bind_class;
		slim_pix window_pix;
		
		slim_int count;
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetProgramiv(program,WEBGL_ACTIVE_UNIFORMS,&count);
		if(count<=index)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		glGetProgramiv(program,WEBGL_ACTIVE_UNIFORM_MAX_LENGTH,&maxLen);
		strhandle=slim_handle_alloc(sizeof(slim_char*)*(maxLen+1));
		if(!strhandle){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}

		val_str=slim_handle_lock(strhandle);
		glGetProgramiv(program,GL_ACTIVE_UNIFORM_MAX_LENGTH,&length);
		glGetActiveUniform(program,index,length,slim_nil,&size,&type,(GLchar*)val_str);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		slim_handle_unlock(hWebGLInstanceID);
		val = DOMString_NewSS(val_str, slim_strlen(val_str));
		slim_handle_unlock(strhandle);
		hWebGLActiveInfo=slim_handle_alloc(sizeof(TWEBGLActiveInfo));
		if(!hWebGLActiveInfo){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_free(strhandle);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		activeInfo=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLActiveInfo, slim_nil,SLIM_DOM712_IF_WebGLActiveInfo,slim_true);
		if (TDOMObj_IsNil(activeInfo))
		{
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_free(hWebGLActiveInfo);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
        
		iWebGLActiveInfo=(TWEBGLActiveInfo*)slim_handle_lock(hWebGLActiveInfo);
		iWebGLActiveInfo->fname=val;
		iWebGLActiveInfo->fsize=size;
		iWebGLActiveInfo->ftype=type;
		slim_handle_unlock(hWebGLActiveInfo);
		TDOMObj_SetWebGLObjectValue(engine_class,activeInfo,(slim_handle) hWebGLActiveInfo);
		TScriptEngine_SetReturn_obj(in_engine,activeInfo);
	}
	else
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
	}
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getActiveUniform()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getAttachedShaders(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int program,count;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
	slim_handle hWebGLInstanceID,hWebGLProgram;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLProgram* iWebGLProgram;
	slim_handle hShaders;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getAttachedShaders);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAttachedShaders()"));
    SLIM_DP(("DOM712_Method_getAttachedShaders"));
#endif
    /*
       WebGLRenderingContext     retval = WebGLShader, args = {WebGLProgram program}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getAttachedShaders->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getAttachedShaders()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	/*Get Program value: */
	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, element_obj);

	if (SLIM_DOM712_IF_WebGLProgram!=iftype) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hWebGLProgram=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iWebGLProgram=(TWEBGLProgram*)slim_handle_lock(hWebGLProgram);
	program=iWebGLProgram->fprogram;

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	count=iWebGLProgram->fAScount;
	hShaders=iWebGLProgram->fASList;
	slim_handle_unlock(hWebGLProgram);
	if(count)
	{
		jsFCellObject *obj;
		TJSObject self;
		jsFState *state;
		slim_handle* shaders=slim_handle_lock(hShaders);
		slim_int i;
		TDOMBindClass *bind_class;
		slim_pix window_pix;
		state = sii_reint_cast(jsbFThread *, in_engine->fThread);
		obj = jsFState_NewCellArrayObject(state, 0, sii_nil);
		if (!obj) {
			slim_handle_unlock(hShaders);
			slim_handle_unlock(hWebGLInstanceID);
			slim_handle_free(hShaders);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		self = sii_down_cast(TJSObject, obj);
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		for(i=0;i<count;i++)
		{
			TDOMValue val;
			jsFValue* jval=&val;
			TDOMObj shaderobj;

			shaderobj=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, shaders[i], slim_nil,SLIM_DOM712_IF_WebGLShader,slim_true);
			TDOMValue_SetObj(&val,engine_class, shaderobj);
			jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, i,*jval );
		}
		slim_handle_unlock(hShaders);
		TScriptEngine_SetReturn_obj(in_engine,(TDOMObj)obj);
	}
	else
	{
		jsFCellObject * obj;
		jsFState * state = sii_reint_cast(jsbFThread *, in_engine->fThread);
		obj = jsFState_NewCellArrayObject(state, 0, sii_nil);
		if (!obj) {
			slim_handle_unlock(hWebGLInstanceID);
			slim_handle_free(hShaders);
			TScriptEngine_SetMemoryError(in_engine);
            return;
		}
		TScriptEngine_SetReturn_obj(in_engine,(TDOMObj)obj);
	}
	slim_handle_unlock(hWebGLInstanceID);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getAttachedShaders()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getAttribLocation(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int program,retVal;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
    TDOMString name;
	slim_handle hWebGLInstanceID,hWebGLProgram;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLProgram* iWebGLProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getAttribLocation);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAttribLocation()"));
    SLIM_DP(("DOM712_Method_getAttribLocation"));
#endif
    /*
       WebGLRenderingContext     retval = long, args = {WebGLProgram program,  DOMString name}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getAttribLocation->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getAttribLocation()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get program value: */
    err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
    
    iftype = TDOMObj_GetInterface(engine_class, element_obj);

    if (SLIM_DOM712_IF_WebGLProgram!=iftype) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
	}
    hWebGLProgram=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iWebGLProgram=(TWEBGLProgram*)slim_handle_lock(hWebGLProgram);
	program=iWebGLProgram->fprogram;
	slim_handle_unlock(hWebGLProgram);
	
    /*Get name: */
    name=TDOMArgs_ToString(in_engine,in_argv,1);
    if (!name) {
            return;
	}

    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	
	{
		slim_int i=0;
		slim_char* val_str=TDOMString_Lock(name);
		for(;i<name->fLength;i++)
		{
			if(val_str[i]=='\"' || val_str[i]=='$' || val_str[i]=='@' || val_str[i]=='\\' || val_str[i]=='\'' || val_str[i]=='`')
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
				slim_handle_unlock(hWebGLInstanceID);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
		}
		TDOMString_Unlock(name);
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	retVal = glGetAttribLocation(program,(GLchar*)(TDOMString_Lock(name)));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TDOMString_Unlock(name);
    TDOMString_Delete(name);
    TScriptEngine_SetReturn_long(in_engine,retVal);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getAttribLocation()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getBufferParameter(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target,pname,retVal;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_getBufferParameter);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getBufferParameter()"));
    SLIM_DP(("DOM712_Method_getBufferParameter"));
#endif
	/*
       WebGLRenderingContext     retval = any, args = {unsigned long target,  unsigned long pname}, exceptions = {}
	*/

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getBufferParameter->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getBufferParameter()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &pname)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch(pname)
	{
		case WEBGL_BUFFER_SIZE:
		case WEBGL_BUFFER_USAGE:
			break;
		default:
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
	}
	if(target==WEBGL_ARRAY_BUFFER)
	{
		if(!iWebGLInstanceID->fcurrentArrayBuffer)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
	}
	else if (target==WEBGL_ELEMENT_ARRAY_BUFFER)
	{
		if(!iWebGLInstanceID->fcurrentElementBuffer)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glGetBufferParameteriv(target,pname,&retVal);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_long(in_engine,retVal);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getBufferParameter()");
	TScriptEngine_SetReturn_void(in_engine);
#endif	/* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getContextAttributes(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	TDOMObj ctxAttr;
	slim_handle hWebGLInstanceID;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
#endif
    /*TODO*/
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getContextAttributes);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getContextAttributes()"));
    SLIM_DP(("DOM712_Method_getContextAttributes"));
#endif
    /*
       WebGLRenderingContext     retval = WebGLContextAttributes, args = {}, exceptions = {}
     */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getContextAttributes->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getContextAttributes()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	ctxAttr=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLInstanceID, slim_nil,SLIM_DOM712_IF_WebGLContextAttributes,slim_false);
	if (TDOMObj_IsNil(ctxAttr))
	{
		TScriptEngine_SetReturn_null(in_engine);
		
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,ctxAttr, hWebGLInstanceID);
	TScriptEngine_SetReturn_obj(in_engine,ctxAttr);
#else	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getContextAttributes()");
	TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_getError(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
		slim_handle hWebGLInstanceID;
		TWEBGLinstanceID* iWebGLInstanceID;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getError);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getError()"));
    SLIM_DP(("DOM712_Method_getError"));
#endif
    /*
       WebGLRenderingContext     retval = unsignedlong, args = {}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getError->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getError()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iWebGLInstanceID->invalidOp)
	{
		TScriptEngine_SetReturn_long(in_engine,iWebGLInstanceID->invalidOp);
		iWebGLInstanceID->invalidOp=0;
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	TScriptEngine_SetReturn_long(in_engine,glGetError());
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getError()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getExtension(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TDOMString name;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int retVal;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getExtension);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getExtension()"));
    SLIM_DP(("DOM712_Method_getExtension"));
#endif
    /*
       WebGLRenderingContext     retval = object, args = {DOMString name}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getExtension->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getExtension()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get name: */
    name=TDOMArgs_ToString(in_engine,in_argv,0);
    if (!name) {
		return;
	}
    hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	retVal=webGLgetExtensionPeer(iWebGLInstanceID,TDOMString_Lock(name));
	slim_handle_unlock(hWebGLInstanceID);
	if(retVal)
		TScriptEngine_SetReturn_long(in_engine,retVal);
	else
		TScriptEngine_SetReturn_null(in_engine);
    TDOMString_Unlock(name);
    TDOMString_Delete(name);
#else	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getExtension()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_getFloat32(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* retVal;
	slim_float* retValf;
	slim_bool littleEndian=slim_true;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
        SLIM_ENTER(DOM712_Method_getFloat32);
        SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getFloat32()"));
        SLIM_DP(("DOM712_Method_getFloat32"));
#endif
        /*
           DataView                  retval = float, args = {in unsigned long byteOffset, in optional boolean littleEndian}, exceptions = {}
         */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getFloat32->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getFloat32()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==2)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 1);
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-3>index)
		{
			jsFValue jsval;
			retVal=slim_handle_lock(arraybufferinfo->farray);
			retVal+=arraybufferinfo->fbyteLength+index;
			retValf=(slim_float*)retVal;
			slim_handle_unlock(arraybufferinfo->farray);
			if(!littleEndian)
			{
				slim_float retVall=retValf[0];
				slim_byte *tmp=(slim_byte*)retValf;
				retVal=(slim_byte*)&retVall;
				retVal[0]=tmp[3];
				retVal[1]=tmp[2];
				retVal[2]=tmp[1];
				retVal[3]=tmp[0];
				jsval=jsFValue_NumberDoubleToValue((slim_double )retVall,(jsFState*) in_engine->fThread);
			}
			else
				jsval=jsFValue_NumberDoubleToValue((slim_double )retValf[0],(jsFState*) in_engine->fThread);
			TScriptEngine_SetReturn_value(in_engine,&jsval);
		}
		else
		{
			TScriptEngine_SetReturn_null(in_engine);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getFloat32()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_getFloat64(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* retVal;
	slim_double* retValf;
	slim_bool littleEndian=slim_true;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_getFloat64);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getFloat64()"));
    SLIM_DP(("DOM712_Method_getFloat64"));
#endif
    /*
       DataView                  retval = double, args = {in unsigned long byteOffset, in optional boolean littleEndian}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getFloat64->fArgs) {
	} else {
            SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getFloat64()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==2)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 1);
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-3>index)
		{
			jsFValue jsval;
			retVal=slim_handle_lock(arraybufferinfo->farray);
			retVal+=arraybufferinfo->fbyteLength+index;
			retValf=(slim_double*)retVal;
			slim_handle_unlock(arraybufferinfo->farray);
			if(!littleEndian)
			{
				slim_double retVall=retValf[0];
				slim_byte *tmp=(slim_byte*)retValf;
				retVal=(slim_byte*)&retVall;
				retVal[0]=tmp[7];
				retVal[1]=tmp[6];
				retVal[2]=tmp[5];
				retVal[3]=tmp[4];
				retVal[4]=tmp[3];
				retVal[5]=tmp[2];
				retVal[6]=tmp[1];
				retVal[7]=tmp[0];
				jsval=jsFValue_NumberDoubleToValue((slim_double )retVall,(jsFState*) in_engine->fThread);
			}
			else
				jsval=jsFValue_NumberDoubleToValue((slim_double )retValf[0],(jsFState*) in_engine->fThread);
			TScriptEngine_SetReturn_value(in_engine,&jsval);
		}
		else
		{
			TScriptEngine_SetReturn_null(in_engine);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getFloat64()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}

slim_bool
DOM712_Validate_getFramebufferAttachmentParameter(slim_int target, slim_int pname)
{
        switch(pname)
        {
	case WEBGL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME:
	case WEBGL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE:
	case WEBGL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL:
	case WEBGL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE:
		return slim_true;
		break;
	default:
		return slim_false;
	}
}
void
DOM712_Method_getFramebufferAttachmentParameter(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target,attachment,pname;
    slim_int params;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	TScriptEngineClass * engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getFramebufferAttachmentParameter);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getFramebufferAttachmentParameter()"));
    SLIM_DP(("DOM712_Method_getFramebufferAttachmentParameter"));
#endif
    /*
       WebGLRenderingContext     retval = any, args = {unsigned long target,  unsigned long attachment, unsigned long pname}, exceptions = {}
     */
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getFramebufferAttachmentParameter->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getFramebufferAttachmentParameter()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &attachment)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &pname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

    hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(target!=WEBGL_FRAMEBUFFER)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_null(in_engine);
	}
    else
	{
        if(pname==WEBGL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)
        { 
			TDOMObj out_obj=slim_nil;

			if(iWebGLInstanceID->framebuffer && iWebGLInstanceID->framebuffer!=iWebGLInstanceID->fdestFramebuffer)
			{
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glGetFramebufferAttachmentParameteriv(target,attachment,WEBGL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&params);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
			}
			else
			{
				iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
			}

			if(params==WEBGL_TEXTURE)
			{
				slim_handle hWebGLTexture;
				TDOMBindClass *bind_class;
				slim_pix window_pix;
				TWEBGLTexture* iWebGLTexture;
				if(iWebGLInstanceID->framebuffer && iWebGLInstanceID->framebuffer!=iWebGLInstanceID->fdestFramebuffer)
				{
					WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
					glGetFramebufferAttachmentParameteriv(target,attachment,WEBGL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&params);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
					checkError();
#endif
					bind_class = TScriptEngineClass_GetBindClass(engine_class);
					window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
					hWebGLTexture=slim_handle_alloc(sizeof(TWEBGLTexture));
					if(!hWebGLTexture){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					
					out_obj=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLTexture, slim_nil,SLIM_DOM712_IF_WebGLTexture,slim_true);
					if (TDOMObj_IsNil(out_obj))
					{
						TScriptEngine_SetReturn_null(in_engine);
						slim_handle_free(hWebGLTexture);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					
					iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);
					iWebGLTexture->ftexture=params;
					iWebGLTexture->fisNPOT=slim_false;
					iWebGLTexture->fwidth=0;
					iWebGLTexture->fheight=0;
					iWebGLTexture->fformat=0;
					iWebGLTexture->ftype=0;
					iWebGLTexture->fparent=hWebGLInstanceID;
					slim_handle_unlock(hWebGLTexture);
					
					TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hWebGLTexture);
					TScriptEngine_SetReturn_obj(in_engine,out_obj);
				}
				else
				{
					iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
					TScriptEngine_SetReturn_null(in_engine);
				}

			}
			else if (params==WEBGL_RENDERBUFFER)
			{	
				slim_handle hWebGLRenderInstance;
				TWEBGLRnrBuffInstance* iWebGLRenderInstance;
				TDOMBindClass *bind_class;
				slim_pix window_pix;
				if(iWebGLInstanceID->framebuffer && iWebGLInstanceID->framebuffer!=iWebGLInstanceID->fdestFramebuffer)
				{
					WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
					glGetFramebufferAttachmentParameteriv(target,attachment,WEBGL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&params);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
					checkError();
#endif
					hWebGLRenderInstance=slim_handle_alloc(sizeof(TWEBGLRnrBuffInstance));
					if(!hWebGLRenderInstance){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					
					bind_class = TScriptEngineClass_GetBindClass(engine_class);
					window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
					out_obj=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLRenderInstance, slim_nil,SLIM_DOM712_IF_WebGLRenderbuffer,slim_true);
					if (TDOMObj_IsNil(out_obj))
					{
						TScriptEngine_SetReturn_null(in_engine);
						slim_handle_free(hWebGLRenderInstance);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					iWebGLRenderInstance=(TWEBGLRnrBuffInstance*)slim_handle_lock(hWebGLRenderInstance);
					iWebGLRenderInstance->fbufferid=params;
					iWebGLRenderInstance->fattachment=0;
					iWebGLRenderInstance->finternalFormat=0;
					iWebGLRenderInstance->fparent=hWebGLInstanceID;
					slim_handle_unlock(hWebGLRenderInstance);
					
					TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hWebGLRenderInstance);
					TScriptEngine_SetReturn_obj(in_engine,out_obj);
				}
				else
				{
					iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
					TScriptEngine_SetReturn_null(in_engine);
				}
			}
			else
			{
				TScriptEngine_SetReturn_null(in_engine);
			}			
		}
		else if(pname==WEBGL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE || pname==WEBGL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL || pname==WEBGL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE)
		{
			if(iWebGLInstanceID->framebuffer && iWebGLInstanceID->framebuffer!=iWebGLInstanceID->fdestFramebuffer)
			{
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glGetFramebufferAttachmentParameteriv(target,attachment,pname,&params);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
				TScriptEngine_SetReturn_long(in_engine,params);
			}
			else
			{
				iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
				TScriptEngine_SetReturn_null(in_engine);
			}
			
		}
		else
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
			TScriptEngine_SetReturn_null(in_engine);
		}			
	}

	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getFramebufferAttachmentParameter()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getInt16(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* retVal;
	slim_short* retValf;
	slim_bool littleEndian=slim_true;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_getInt16);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getInt16()"));
    SLIM_DP(("DOM712_Method_getInt16"));
#endif
    /*
       DataView                  retval = short, args = {in unsigned long byteOffset, in optional boolean littleEndian}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getInt16->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getInt16()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==2)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 1);
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-1>index)
		{
			jsFValue jsval;
			retVal=slim_handle_lock(arraybufferinfo->farray);
			retVal+=arraybufferinfo->fbyteLength+index;
			retValf=(slim_short*)retVal;
			slim_handle_unlock(arraybufferinfo->farray);
			if(!littleEndian)
			{
				slim_short retVall=retValf[0];
				slim_byte *tmp=(slim_byte*)retValf;
				retVal=(slim_byte*)&retVall;
				retVal[0]=tmp[1];
				retVal[1]=tmp[0];
				
				jsval=jsFValue_NumberDoubleToValue((slim_double )retVall,(jsFState*) in_engine->fThread);
			}
			else
				jsval=jsFValue_NumberDoubleToValue((slim_double )retValf[0],(jsFState*) in_engine->fThread);
			TScriptEngine_SetReturn_value(in_engine,&jsval);
		}
		else
		{
			TScriptEngine_SetReturn_null(in_engine);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getUint16()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_getInt32(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* retVal;
	slim_int* retValf;
	slim_bool littleEndian=slim_true;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_getInt32);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getInt32()"));
    SLIM_DP(("DOM712_Method_getInt32"));
#endif
    /*
       DataView                  retval = long, args = {in unsigned long byteOffset, in optional boolean littleEndian}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getInt32->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getInt32()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==2)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 1);
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-3>index)
		{
			jsFValue jsval;
			retVal=slim_handle_lock(arraybufferinfo->farray);
			retVal+=arraybufferinfo->fbyteLength+index;
			retValf=(slim_int*)retVal;
			slim_handle_unlock(arraybufferinfo->farray);
			if(!littleEndian)
			{
				slim_int retVall=retValf[0];
				slim_byte *tmp=(slim_byte*)retValf;
				retVal=(slim_byte*)&retVall;
				retVal[0]=tmp[3];
				retVal[1]=tmp[2];
				retVal[2]=tmp[1];
				retVal[3]=tmp[0];
				jsval=jsFValue_NumberDoubleToValue((slim_double )retVall,(jsFState*) in_engine->fThread);
			}
			else
				jsval=jsFValue_NumberDoubleToValue((slim_double )retValf[0],(jsFState*) in_engine->fThread);
			TScriptEngine_SetReturn_value(in_engine,&jsval);
		}
		else
		{
			TScriptEngine_SetReturn_null(in_engine);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getInt32()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_getInt8(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* retVal;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_getInt8);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getInt8()"));
    SLIM_DP(("DOM712_Method_getInt8"));
#endif
    /*
       DataView                  retval = char, args = {in unsigned long byteOffset}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getInt8->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getInt8()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset>index)
		{
			retVal=slim_handle_lock(arraybufferinfo->farray);
			retVal+=arraybufferinfo->fbyteLength+index;
			slim_handle_unlock(arraybufferinfo->farray);
			TScriptEngine_SetReturn_long(in_engine,(slim_int) retVal[0]);
		}
		else
		{
			TScriptEngine_SetReturn_null(in_engine);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getInt8()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}

void
DOM712_Method_getParameter(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int pname;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_int length=0;
    TDOMString val;
    slim_float ret_valuesf[4];
    slim_int ret_valuesi[4];
    slim_char* ret_string;
    jsFValue arrayValues[4];
    jsFCellObject *obj;
    TJSObject self;
    jsFState *state;
	TScriptEngineClass * engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getParameter);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getParameter()"));
    SLIM_DP(("DOM712_Method_getParameter"));
#endif
    /*
       WebGLRenderingContext     retval = any, args = {unsigned long pname}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getParameter->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getParameter()");
	}
			
#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &pname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
            return;
	}

    hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

    switch(pname)
    {
	case WEBGL_COMPRESSED_TEXTURE_FORMATS:
		{
			slim_handle hinfo;
			WebGLArrayInfo *info;
			TDOMObj out_obj;
			TDOMBindClass *bind_class;
			slim_pix window_pix;
			TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);	
			hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
			if(!hinfo){
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
			info->fcellSize=sizeof(slim_word);
			info->fbyteOffset=0;
			info->fBufferUseCnt=slim_true;

			info->fbyteLength=0;
			info->fcount=0;
			info->fmaxCount=-1;
			info->farray=(slim_handle)slim_handle_alloc(sizeof(slim_word));
			if(!info->farray){
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			info->fNaNarray=slim_handle_alloc(sizeof(slim_word));
			if(!info->fNaNarray){
				slim_handle_free(hinfo);
				slim_handle_free(info->farray);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			bind_class = TScriptEngineClass_GetBindClass(engine_class);
			window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
			out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_Uint32Array);
			if (TDOMObj_IsNil(out_obj))
			{
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hinfo);
			slim_handle_unlock(hinfo);
			out_obj->fClass->fID=SLIM_OBJCLASS_DOM_TYPEDARRAY;
			TScriptEngine_SetReturn_obj(in_engine, out_obj);
			break;
		}
	case WEBGL_CURRENT_PROGRAM:
		{
			TDOMObj program;
			TDOMBindClass *bind_class;
			slim_pix window_pix;
			if(iWebGLInstanceID->fcurrentProgram)
			{
				bind_class = TScriptEngineClass_GetBindClass(engine_class);
				window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
				program=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, iWebGLInstanceID->fcurrentProgram, slim_nil,SLIM_DOM712_IF_WebGLProgram,slim_false);
				if (TDOMObj_IsNil(program))
				{
					TScriptEngine_SetReturn_null(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				TDOMObj_SetWebGLObjectValue(engine_class,program,iWebGLInstanceID->fcurrentProgram);
				TScriptEngine_SetReturn_obj(in_engine,program);
			}
			else
				TScriptEngine_SetReturn_null(in_engine);
			break;
		}
	case WEBGL_TEXTURE_BINDING_2D:
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTexture2D);
			if(textures[iWebGLInstanceID->factiveTexture])
			{
				TWEBGLTexture* iwebGLtexture= slim_handle_lock(textures[iWebGLInstanceID->factiveTexture]);
				if(iwebGLtexture->fremoved)
				{
					TScriptEngine_SetReturn_null(in_engine);
				}
				else
				{
					TDOMObj texture;
					TDOMBindClass *bind_class;
					slim_pix window_pix;
					bind_class = TScriptEngineClass_GetBindClass(engine_class);
					window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
					texture=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, textures[iWebGLInstanceID->factiveTexture], slim_nil,SLIM_DOM712_IF_WebGLTexture,slim_false);
					if (TDOMObj_IsNil(texture))
					{
						slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
						slim_handle_unlock(hWebGLInstanceID);
						TScriptEngine_SetReturn_null(in_engine);
						return;
					}
					TDOMObj_SetWebGLObjectValue(engine_class,texture,textures[iWebGLInstanceID->factiveTexture]);
					TScriptEngine_SetReturn_obj(in_engine,texture);
				}
				slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
			}
			else
				TScriptEngine_SetReturn_null(in_engine);
			slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);	
			break;
		}
	case WEBGL_TEXTURE_BINDING_CUBE_MAP:
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
			if(textures[iWebGLInstanceID->factiveTexture])
			{
				TWEBGLTexture* iwebGLtexture= slim_handle_lock(textures[iWebGLInstanceID->factiveTexture]);
				if(iwebGLtexture->fremoved)
				{
					TScriptEngine_SetReturn_null(in_engine);
				}
				else
				{
					TDOMObj texture;
					TDOMBindClass *bind_class;
					slim_pix window_pix;
					bind_class = TScriptEngineClass_GetBindClass(engine_class);
					window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
					texture=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, textures[iWebGLInstanceID->factiveTexture], slim_nil,SLIM_DOM712_IF_WebGLTexture,slim_false);
					if (TDOMObj_IsNil(texture))
					{
						slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
						slim_handle_unlock(hWebGLInstanceID);
						TScriptEngine_SetReturn_null(in_engine);
						return;
					}
					TDOMObj_SetWebGLObjectValue(engine_class,texture,textures[iWebGLInstanceID->factiveTexture]);
					TScriptEngine_SetReturn_obj(in_engine,texture);
				}
				slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
			}
			else
				TScriptEngine_SetReturn_null(in_engine);
			slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
			break;
		}
	case WEBGL_ELEMENT_ARRAY_BUFFER_BINDING:
		{
			TDOMObj buffer;
			TDOMBindClass *bind_class;
			slim_pix window_pix;

			if(iWebGLInstanceID->fcurrentElementBuffer)
			{
				bind_class = TScriptEngineClass_GetBindClass(engine_class);
				window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
				buffer=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, iWebGLInstanceID->fcurrentElementBuffer, slim_nil,SLIM_DOM712_IF_WebGLBuffer,slim_false);
				if (TDOMObj_IsNil(buffer))
				{
					TScriptEngine_SetReturn_null(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				TDOMObj_SetWebGLObjectValue(engine_class,buffer,iWebGLInstanceID->fcurrentElementBuffer);
				TScriptEngine_SetReturn_obj(in_engine,buffer);
			}
			else
				TScriptEngine_SetReturn_null(in_engine);
			break;
		}
	case WEBGL_FRAMEBUFFER_BINDING:
		{
			TDOMObj buffer;
			TDOMBindClass *bind_class;
			slim_pix window_pix;
			if(iWebGLInstanceID->fCurrentFramebuffer)
			{
				bind_class = TScriptEngineClass_GetBindClass(engine_class);
				window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
				buffer=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, iWebGLInstanceID->fCurrentFramebuffer, slim_nil,SLIM_DOM712_IF_WebGLFramebuffer,slim_false);
				if (TDOMObj_IsNil(buffer))
				{
					TScriptEngine_SetReturn_null(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				
				TDOMObj_SetWebGLObjectValue(engine_class,buffer,iWebGLInstanceID->fCurrentFramebuffer);
				TScriptEngine_SetReturn_obj(in_engine,buffer);
			}
			else
				TScriptEngine_SetReturn_null(in_engine);
			break;
		}
	case WEBGL_RENDERBUFFER_BINDING:
		{
			TDOMObj buffer;
			TDOMBindClass *bind_class;
			slim_pix window_pix;
			if(iWebGLInstanceID->fcurrentRenderBuffer)
			{
				bind_class = TScriptEngineClass_GetBindClass(engine_class);
				window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
				buffer=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, iWebGLInstanceID->fcurrentRenderBuffer, slim_nil,SLIM_DOM712_IF_WebGLRenderbuffer,slim_false);
				if (TDOMObj_IsNil(buffer))
				{
					TScriptEngine_SetReturn_null(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				TDOMObj_SetWebGLObjectValue(engine_class,buffer,iWebGLInstanceID->fcurrentRenderBuffer);
				TScriptEngine_SetReturn_obj(in_engine,buffer);
			}
			else
				TScriptEngine_SetReturn_null(in_engine);
			break;	
		}
	case WEBGL_ACTIVE_TEXTURE:        //1 int
	case WEBGL_ALPHA_BITS:
	case WEBGL_BLEND_DST_ALPHA:
	case WEBGL_BLEND_DST_RGB:
	case WEBGL_BLEND_EQUATION_ALPHA:
	case WEBGL_BLEND_SRC_ALPHA:
	case WEBGL_BLEND_SRC_RGB:
	case WEBGL_BLEND_EQUATION_RGB:
	case WEBGL_BLUE_BITS:
	case WEBGL_CULL_FACE_MODE:
	case WEBGL_DEPTH_BITS:
	case WEBGL_DEPTH_FUNC:
	case WEBGL_FRONT_FACE:
	case WEBGL_GENERATE_MIPMAP_HINT:
	case WEBGL_GREEN_BITS:
	case WEBGL_MAX_COMBINED_TEXTURE_IMAGE_UNITS:
	case WEBGL_MAX_CUBE_MAP_TEXTURE_SIZE:
	case WEBGL_MAX_FRAGMENT_UNIFORM_VECTORS:
	case WEBGL_MAX_RENDERBUFFER_SIZE:
	case WEBGL_MAX_TEXTURE_IMAGE_UNITS:
	case WEBGL_MAX_TEXTURE_SIZE:
	case WEBGL_MAX_VARYING_VECTORS:
	case WEBGL_MAX_VERTEX_TEXTURE_IMAGE_UNITS:
	case WEBGL_MAX_VERTEX_UNIFORM_VECTORS:
	case WEBGL_NUM_COMPRESSED_TEXTURE_FORMATS:
	case WEBGL_PACK_ALIGNMENT:
	case WEBGL_RED_BITS:
	case WEBGL_SAMPLES:
	case WEBGL_SAMPLE_BUFFERS:
	case WEBGL_STENCIL_BACK_FAIL:
	case WEBGL_STENCIL_BACK_FUNC:
	case WEBGL_STENCIL_BACK_PASS_DEPTH_FAIL:
	case WEBGL_STENCIL_BACK_PASS_DEPTH_PASS:
	case WEBGL_STENCIL_BACK_REF:
	case WEBGL_STENCIL_BACK_VALUE_MASK:
	case WEBGL_STENCIL_BACK_WRITEMASK:
	case WEBGL_STENCIL_BITS:
	case WEBGL_STENCIL_CLEAR_VALUE:
	case WEBGL_STENCIL_FAIL:
	case WEBGL_STENCIL_FUNC:
	case WEBGL_STENCIL_PASS_DEPTH_FAIL:
	case WEBGL_STENCIL_PASS_DEPTH_PASS:
	case WEBGL_STENCIL_REF:
	case WEBGL_STENCIL_VALUE_MASK:
	case WEBGL_STENCIL_WRITEMASK:
	case WEBGL_SUBPIXEL_BITS:
	case WEBGL_UNPACK_ALIGNMENT:
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetIntegerv(pname,ret_valuesi);
		TScriptEngine_SetReturn_long(in_engine,ret_valuesi[0]);
		break;
	case WEBGL_MAX_VERTEX_ATTRIBS:
		TScriptEngine_SetReturn_long(in_engine,16);
		break;
	case WEBGL_BLEND:
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetIntegerv(pname,ret_valuesi);
		TScriptEngine_SetReturn_boolean(in_engine,(slim_bool)ret_valuesi[0]);
		break;
	case WEBGL_UNPACK_COLORSPACE_CONVERSION_WEBGL:
		TScriptEngine_SetReturn_long(in_engine,iWebGLInstanceID->fpixelStoreiUCCW);
		break;
	case WEBGL_DEPTH_CLEAR_VALUE:        //float
	case WEBGL_LINE_WIDTH:
	case WEBGL_POLYGON_OFFSET_FACTOR:
	case WEBGL_POLYGON_OFFSET_UNITS:
	case WEBGL_SAMPLE_COVERAGE_VALUE:
		{
		    TDOMValue tmp;
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glGetFloatv(pname,ret_valuesf);
		    TDOMValue_SetDouble(in_engine,&tmp,ret_valuesf[0]);
		    TScriptEngine_SetReturn_value(in_engine,&tmp);
		    break;
		}
	case WEBGL_MAX_VIEWPORT_DIMS:        //2 int's
		{
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glGetIntegerv(pname,ret_valuesi);

			state = sii_reint_cast(jsbFThread *, in_engine->fThread);
			obj = jsFState_NewCellArrayObject(state, 0, sii_nil);

		    self = sii_down_cast(TJSObject, obj);

		    arrayValues[0]=jsFValue_NumberIntegerToValue(ret_valuesi[0],(jsFState*) in_engine->fThread);
		    arrayValues[1]=jsFValue_NumberIntegerToValue(ret_valuesi[1],(jsFState*) in_engine->fThread);

		    jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 0,arrayValues[0] );
		    jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 1,arrayValues[1] );

		    TScriptEngine_SetReturn_obj(in_engine,(TDOMObj)obj);
		    break;
		}
	case WEBGL_ALIASED_LINE_WIDTH_RANGE:        //2 float's
	case WEBGL_ALIASED_POINT_SIZE_RANGE:
	case WEBGL_DEPTH_RANGE:
		{
		        
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glGetFloatv(pname,ret_valuesf);
		    state = sii_reint_cast(jsbFThread *, in_engine->fThread);
		    obj = jsFState_NewCellArrayObject(state, 0, sii_nil);

		    self = sii_down_cast(TJSObject, obj);

		    arrayValues[0]=jsFValue_NumberDoubleToValue(ret_valuesf[0],(jsFState*) in_engine->fThread);
		    arrayValues[1]=jsFValue_NumberDoubleToValue(ret_valuesf[1],(jsFState*) in_engine->fThread);

		    jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 0,arrayValues[0] );
		    jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 1,arrayValues[1] );

		    TScriptEngine_SetReturn_obj(in_engine,(TDOMObj)obj);
		    break;
		}
	case WEBGL_SCISSOR_BOX:        //4int's
	case WEBGL_VIEWPORT:
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetIntegerv(pname,ret_valuesi);


		state = sii_reint_cast(jsbFThread *, in_engine->fThread);
		obj = jsFState_NewCellArrayObject(state, 0, sii_nil);

		self = sii_down_cast(TJSObject, obj);

		arrayValues[0]=jsFValue_NumberIntegerToValue(ret_valuesi[0],(jsFState*) in_engine->fThread);
		arrayValues[1]=jsFValue_NumberIntegerToValue(ret_valuesi[1],(jsFState*) in_engine->fThread);
		arrayValues[2]=jsFValue_NumberIntegerToValue(ret_valuesi[2],(jsFState*) in_engine->fThread);
		arrayValues[3]=jsFValue_NumberIntegerToValue(ret_valuesi[3],(jsFState*) in_engine->fThread);

		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 0,arrayValues[0] );
		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 1,arrayValues[1] );
		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 2,arrayValues[2] );
		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 3,arrayValues[3] );

		TScriptEngine_SetReturn_obj(in_engine,(TDOMObj)obj);
		break;
	case WEBGL_COLOR_CLEAR_VALUE:        //4 float's
	case WEBGL_BLEND_COLOR:
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetFloatv(pname,ret_valuesf);

		state = sii_reint_cast(jsbFThread *, in_engine->fThread);
		obj = jsFState_NewCellArrayObject(state, 0, sii_nil);

		self = sii_down_cast(TJSObject, obj);

		arrayValues[0]=jsFValue_NumberDoubleToValue(ret_valuesf[0],(jsFState*) in_engine->fThread);
		arrayValues[1]=jsFValue_NumberDoubleToValue(ret_valuesf[1],(jsFState*) in_engine->fThread);
		arrayValues[2]=jsFValue_NumberDoubleToValue(ret_valuesf[2],(jsFState*) in_engine->fThread);
		arrayValues[3]=jsFValue_NumberDoubleToValue(ret_valuesf[3],(jsFState*) in_engine->fThread);

		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 0,arrayValues[0] );
		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 1,arrayValues[1] );
		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 2,arrayValues[2] );
		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 3,arrayValues[3] );

		TScriptEngine_SetReturn_obj(in_engine,(TDOMObj)obj);
		break;
	case WEBGL_CULL_FACE:        //boolean
	case WEBGL_DEPTH_TEST:
	case WEBGL_DEPTH_WRITEMASK:
	case WEBGL_DITHER:
	case WEBGL_POLYGON_OFFSET_FILL:
	case WEBGL_SAMPLE_COVERAGE_INVERT:
	case WEBGL_SCISSOR_TEST:
	case WEBGL_STENCIL_TEST:
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetIntegerv(pname,ret_valuesi);
		TScriptEngine_SetReturn_boolean(in_engine,ret_valuesi[0]);
		break;
	case WEBGL_UNPACK_FLIP_Y_WEBGL:
		TScriptEngine_SetReturn_boolean(in_engine,iWebGLInstanceID->fpixelStoreiUFYW);
		break;
	case WEBGL_UNPACK_PREMULTIPLY_ALPHA_WEBGL:
		TScriptEngine_SetReturn_boolean(in_engine,iWebGLInstanceID->fpixelStoreiUPAW);
		break;
	case WEBGL_COLOR_WRITEMASK:        //4xboolean
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetIntegerv(pname,ret_valuesi);
		state = sii_reint_cast(jsbFThread *, in_engine->fThread);
		obj = jsFState_NewCellArrayObject(state, 0, sii_nil);

		self = sii_down_cast(TJSObject, obj);

		arrayValues[0]=jsFValue_ValueOfBoolean(ret_valuesi[0]);
		arrayValues[1]=jsFValue_ValueOfBoolean(ret_valuesi[1]);
		arrayValues[2]=jsFValue_ValueOfBoolean(ret_valuesi[2]);
		arrayValues[3]=jsFValue_ValueOfBoolean(ret_valuesi[3]);

		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 0,arrayValues[0] );
		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 1,arrayValues[1] );
		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 2,arrayValues[2] );
		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, 3,arrayValues[3] );

		TScriptEngine_SetReturn_obj(in_engine,(TDOMObj)obj);
		break;
	case WEBGL_RENDERER:
	case WEBGL_VENDOR:
		{
		        ret_string=(slim_char*)"ACCESS";
		        length=6;
		        val = DOMString_NewSS(ret_string, length);
		        TScriptEngine_SetReturn_DOMString(in_engine,val);
		        break;
		}
	case WEBGL_SHADING_LANGUAGE_VERSION:
		{
		        ret_string=(slim_char*)"WebGL GLSL ES 1.0 ";
		        length=18;
		        val = DOMString_NewSS(ret_string, length);
		        TScriptEngine_SetReturn_DOMString(in_engine,val);
		        break;
		}
	case WEBGL_VERSION:
		{
		        ret_string=(slim_char*)"WebGL 1.0 ";
		        length=10;
		        val = DOMString_NewSS(ret_string, length);
		        TScriptEngine_SetReturn_DOMString(in_engine,val);
		        break;
		}
	case 0:
		TScriptEngine_SetReturn_null(in_engine);
		break;
	default:
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_null(in_engine);
	}
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getParameter()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getProgramInfoLog(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int program,len;
    TDOMString val;
    slim_handle strhandle;
    slim_char* val_str;
	slim_handle hWebGLInstanceID,hprogram;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int err;
	slim_int param;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getProgramInfoLog);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getProgramInfoLog()"));
    SLIM_DP(("DOM712_Method_getProgramInfoLog"));
#endif
    /*
       WebGLRenderingContext     retval = DOMString, args = {WebGLProgram program}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getProgramInfoLog->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getProgramInfoLog()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	err=GetProgramValue(in_engine,0,1,in_argv,&hprogram);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{
		iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_DOMString(in_engine,DOMString_NewSS((slim_char*)(""),0));
		return;
	}
	else if(err==SLIM_E_OK)
	{
		if(hprogram)
		{
			TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
			if(hWebGLInstanceID!=iprogram->fparent)
			{
				iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hprogram);
				TScriptEngine_SetReturn_DOMString(in_engine,DOMString_NewSS((slim_char*)(""),0));
				return;
			}
			program=iprogram->fprogram;
			slim_handle_unlock(hprogram);
		}
		else program=0;
	
		iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetProgramiv(program,0x8B84,&len);

		strhandle=slim_handle_alloc(sizeof(slim_char)*(len+1));
		if(!strhandle){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		val_str=(slim_char*)slim_handle_lock(strhandle);
		glGetProgramiv(program,GL_INFO_LOG_LENGTH,&param);
		glGetProgramInfoLog(program,param+1,NULL,(GLchar*)val_str);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		slim_handle_unlock(hWebGLInstanceID);
		val = DOMString_NewSS(val_str, len);
		TDOMString_Lock(val);
		slim_handle_unlock(strhandle);
		slim_handle_free(strhandle);
		TScriptEngine_SetReturn_DOMString(in_engine,val);
		TDOMString_Unlock(val);
		
	}
	else
	{
		strhandle=slim_handle_alloc(sizeof(slim_char));
		if(!strhandle){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		val_str=(slim_char*)slim_handle_lock(strhandle);
		val = DOMString_NewSS(val_str, 0);
		TDOMString_Lock(val);
		slim_handle_unlock(strhandle);
		slim_handle_free(strhandle);
		TScriptEngine_SetReturn_DOMString(in_engine,val);
		TDOMString_Unlock(val);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getProgramInfoLog()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getProgramParameter(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int program,pname;
	slim_handle hWebGLInstanceID,hprogram;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int err;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getProgramParameter);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getProgramParameter()"));
    SLIM_DP(("DOM712_Method_getProgramParameter"));
#endif
    /*
       WebGLRenderingContext     retval = any, args = {WebGLProgram program,  unsigned long pname}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getProgramParameter->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getProgramParameter()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	err=GetProgramValue(in_engine,0,2,in_argv,&hprogram);
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{
		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &pname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
        slim_handle_unlock(hWebGLInstanceID);  
		return;
	}
	else if (err==SLIM_E_OK)
	{
		if(hprogram)
		{
			TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
			if(hWebGLInstanceID!=iprogram->fparent)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hprogram);
				TScriptEngine_SetReturn_null(in_engine);
				return;
			}
			program=iprogram->fprogram;
			slim_handle_unlock(hprogram);
		}
		else program=0;
		switch(pname)
		{
		case WEBGL_ATTACHED_SHADERS:
		case WEBGL_ACTIVE_ATTRIBUTES:
		case WEBGL_ACTIVE_UNIFORMS:
			{
				GLint tmp;
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glGetProgramiv(program,pname,&tmp);
				TScriptEngine_SetReturn_long(in_engine,tmp);
				break;
			}
		case WEBGL_DELETE_STATUS:
			{
				TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
				if(iprogram->ftoRemove || iprogram->fremoved)
					TScriptEngine_SetReturn_boolean(in_engine,slim_true);
				else
					TScriptEngine_SetReturn_boolean(in_engine,slim_false);
				slim_handle_unlock(hprogram);
			}
			break;
		case 0:
			TScriptEngine_SetReturn_null(in_engine);
		default:
			{
				slim_int tmp;
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glGetProgramiv(program,pname,&tmp);
				TScriptEngine_SetReturn_boolean(in_engine,tmp);
			}
			
		}
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
	slim_handle_unlock(hWebGLInstanceID);

#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getProgramParameter()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getRenderbufferParameter(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target,pname,retVal;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getRenderbufferParameter);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getRenderbufferParameter()"));
    SLIM_DP(("DOM712_Method_getRenderbufferParameter"));
#endif
    /*
       WebGLRenderingContext     retval = any, args = {unsigned long target,  unsigned long pname}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getRenderbufferParameter->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getRenderbufferParameter()");
	}

    #ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &pname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(target!=WEBGL_RENDERBUFFER)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	switch(pname)
	{
	case WEBGL_RENDERBUFFER_WIDTH:
	case WEBGL_RENDERBUFFER_HEIGHT:
	case WEBGL_RENDERBUFFER_DEPTH_SIZE:
	case WEBGL_RENDERBUFFER_STENCIL_SIZE:
	case WEBGL_RENDERBUFFER_RED_SIZE:
	case WEBGL_RENDERBUFFER_GREEN_SIZE:
	case WEBGL_RENDERBUFFER_BLUE_SIZE:
	case WEBGL_RENDERBUFFER_ALPHA_SIZE:
	case WEBGL_RENDERBUFFER_INTERNAL_FORMAT:
		break;
	default:
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glGetRenderbufferParameteriv(target,pname,&retVal);
	if(retVal==0x88F0)/*GL_DEPTH24_STENCIL8*/
		retVal=WEBGL_DEPTH_STENCIL;
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_long(in_engine,retVal);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getRenderbufferParameter()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getShaderInfoLog(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int shader;
    slim_int len;
    TDOMString val;
    slim_char* val_str;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int err,param;
	slim_handle parent;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getShaderInfoLog);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getShaderInfoLog()"));
    SLIM_DP(("DOM712_Method_getShaderInfoLog"));
#endif
    /*
       WebGLRenderingContext     retval = DOMString, args = {WebGLShader shader}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getShaderInfoLog->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getShaderInfoLog()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetShaderValue(in_engine,0,1,in_argv,&shader,slim_nil,&parent,slim_nil);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_DOMString(in_engine,DOMString_NewSS((slim_char*)(""),0));
		return;
	}
	else if(err==SLIM_E_OK)
	{
		
		if(hWebGLInstanceID!=parent)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_DOMString(in_engine,DOMString_NewSS((slim_char*)(""),0));
			return;
		}
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetShaderiv(shader,WEBGL_INFO_LOG_LENGTH,&len);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
        val_str=slim_memory_alloc(sizeof(slim_char)*len);
		if(!val_str){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		glGetShaderiv(shader,GL_INFO_LOG_LENGTH,&param);
		glGetShaderInfoLog(shader,param+1,NULL,(GLchar*)val_str);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		slim_handle_unlock(hWebGLInstanceID);
        val = DOMString_NewSS(val_str, len);
		slim_memory_free(val_str);
        TScriptEngine_SetReturn_DOMString(in_engine,val);
	}
	else
	{
		val_str=slim_memory_alloc(sizeof(slim_char));
		if(!val_str){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
        val = DOMString_NewSS(val_str, 0);
        TDOMString_Lock(val);
        TScriptEngine_SetReturn_DOMString(in_engine,val);
        TDOMString_Unlock(val);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getShaderInfoLog()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getShaderParameter(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int shader,pname,retVal;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int err;
	slim_handle parent,hshader;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getShaderParameter);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getShaderParameter()"));
    SLIM_DP(("DOM712_Method_getShaderParameter"));
#endif
    /*
       WebGLRenderingContext     retval = any, args = {WebGLShader shader,  unsigned long pname}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getShaderParameter->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getShaderParameter()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get shader value: */
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetShaderValue(in_engine,0,2,in_argv,&shader,&hshader,&parent,slim_nil);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	else if(err==SLIM_E_OK)
	{
        /*Get pname:*/
        if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &pname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
            slim_handle_unlock(hWebGLInstanceID);   
			return;
		}
        
		if(hWebGLInstanceID!=parent)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		switch(pname)
		{
			case WEBGL_DELETE_STATUS:
				{
					TWEBGLShader* ishader=slim_handle_lock(hshader);
					if(ishader->ftoRemove || ishader->fremoved)
						retVal=1;
					else
						retVal=0;
					slim_handle_unlock(hshader);
				}
				break;
			default:
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glGetShaderiv(shader,pname,&retVal);
				
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
		}
		slim_handle_unlock(hWebGLInstanceID);
        if(pname==WEBGL_SHADER_TYPE)
        {
			TScriptEngine_SetReturn_long(in_engine,retVal);
		}
        else if(pname!=0)
        {
			TScriptEngine_SetReturn_boolean(in_engine,retVal);
		}
		else
		{
			TScriptEngine_SetReturn_null(in_engine);
		}
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}

#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getShaderParameter()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getShaderSource(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int shader,len;
    TDOMString val;
    slim_char* val_str;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_handle strhandle;
	slim_int err,param;
	slim_handle parent;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getShaderSource);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getShaderSource()"));
    SLIM_DP(("DOM712_Method_getShaderSource"));
#endif
    /*
       WebGLRenderingContext     retval = DOMString, args = {WebGLShader shader}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getShaderSource->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getShaderSource()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	/*Get shader value: */
	err=GetShaderValue(in_engine,0,1,in_argv,&shader,slim_nil,&parent,slim_nil);
	hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_DOMString(in_engine,DOMString_NewSS((slim_char*)(""),0));
		return;
	}
	else if(err==SLIM_E_OK)
	{

		if(hWebGLInstanceID!=parent)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_DOMString(in_engine,DOMString_NewSS((slim_char*)(""),0));
			return;
		}
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glGetShaderiv(shader,WEBGL_SHADER_SOURCE_LENGTH,&len);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
        strhandle=slim_handle_alloc(sizeof(slim_char)*(len));
		if(!strhandle){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
        val_str=slim_handle_lock(strhandle);
		glGetShaderiv(shader,GL_SHADER_SOURCE_LENGTH,&param);
		glGetShaderSource(shader,param,NULL,(GLchar*)val_str);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		slim_handle_unlock(hWebGLInstanceID);
        val = DOMString_NewSS(val_str, slim_strlen(val_str));
	}
	else
	{
		strhandle=slim_handle_alloc(sizeof(slim_char));
		if(!strhandle){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
        val_str=slim_handle_lock(strhandle);
        val = DOMString_NewSS(val_str, 0);
	}
    slim_handle_unlock(strhandle);
    slim_handle_free(strhandle);
    TScriptEngine_SetReturn_DOMString(in_engine,val);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getShaderSource()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getSupportedExtensions(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_char* extensions;
	slim_int len,i,start,end,extNumber;

	jsFCellObject *obj;
	TJSObject self;
	jsFState *state;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG    
	SLIM_ENTER(DOM712_Method_getSupportedExtensions);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getSupportedExtensions()"));
    SLIM_DP(("DOM712_Method_getSupportedExtensions"));
#endif
    /*
       WebGLRenderingContext     retval = DOMString, args = {}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getSupportedExtensions->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getSupportedExtensions()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	extensions=slim_nil;
	extensions=(slim_char*)glGetString(WEBGL_EXTENSIONS);
	len=0;
	if(extensions)
		len=String_length(extensions);
	i=0;
	state = sii_reint_cast(jsbFThread *, in_engine->fThread);
	obj = jsFState_NewCellArrayObject(state, 0, sii_nil);
	if (!obj) {
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	self = sii_down_cast(TJSObject, obj);
	extNumber=0;
	while(i<len)
	{
		TDOMValue val;
		jsFValue* jval=&val;
		TDOMString DOMExtension;

		start=i;
		end=0;
		while(extensions[i]!=' ' && i<len)
		{
			end++;
			i++;
		}

		DOMExtension=DOMString_NewSS(&extensions[start],end);
		
		TDOMValue_SetDOMString(in_engine,&val,DOMExtension);

		jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, extNumber,*jval );
		extNumber++;
		i++;
	}
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_obj(in_engine,(TDOMObj)obj);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getSupportedExtensions()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_getTexParameter(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target,pname,retVal;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getTexParameter);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getTexParameter()"));
    SLIM_DP(("DOM712_Method_getTexParameter"));
#endif
    /*
       WebGLRenderingContext     retval = any, args = {unsigned long target,  unsigned long pname}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getTexParameter->fArgs) {
	} else {
            SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getTexParameter()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { 
		TScriptEngine_SetReturn_null(in_engine);
        return;
	}
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &pname)) {
		TScriptEngine_SetReturn_null(in_engine);
        return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	
	switch(target){
	case WEBGL_TEXTURE_2D:
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTexture2D);
			if(!textures[iWebGLInstanceID->factiveTexture])
			{
				slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				TScriptEngine_SetReturn_null(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
			slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
			break;
		}
	case WEBGL_TEXTURE_CUBE_MAP:
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
			if(!textures[iWebGLInstanceID->factiveTexture])
			{
				slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				TScriptEngine_SetReturn_null(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
			slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
			break;
		}
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	
	switch(pname){
	case WEBGL_TEXTURE_MAG_FILTER:
	case WEBGL_TEXTURE_MIN_FILTER:
	case WEBGL_TEXTURE_WRAP_S:
	case WEBGL_TEXTURE_WRAP_T:
		break;
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}


	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glGetTexParameteriv(target,pname,&retVal);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_long(in_engine,retVal);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getTexParameter()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getUint16(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* retVal;
	slim_half* retValf;
	slim_bool littleEndian=slim_true;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_getUint16);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getUint16()"));
    SLIM_DP(("DOM712_Method_getUint16"));
#endif
    /*
       DataView                  retval = unsignedshort, args = {in unsigned long byteOffset, in optional boolean littleEndian}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getUint16->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getUint16()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==2)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 1);
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-1>index)
		{
			jsFValue jsval;
			retVal=slim_handle_lock(arraybufferinfo->farray);
			retVal+=arraybufferinfo->fbyteLength+index;
			retValf=(slim_half*)retVal;
			slim_handle_unlock(arraybufferinfo->farray);
			if(!littleEndian)
			{
				slim_half retVall=retValf[0];
				slim_byte *tmp=(slim_byte*)retValf;
				retVal=(slim_byte*)&retVall;
				retVal[0]=tmp[1];
				retVal[1]=tmp[0];

				jsval=jsFValue_NumberDoubleToValue((slim_double )retVall,(jsFState*) in_engine->fThread);
			}
			else
				jsval=jsFValue_NumberDoubleToValue((slim_double )retValf[0],(jsFState*) in_engine->fThread);
			TScriptEngine_SetReturn_value(in_engine,&jsval);
		}
		else
		{
			TScriptEngine_SetReturn_null(in_engine);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getUint16()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_getUint32(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* retVal;
	slim_word* retValf;
	slim_bool littleEndian=slim_true;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
        SLIM_ENTER(DOM712_Method_getUint32);
        SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getUint32()"));
        SLIM_DP(("DOM712_Method_getUint32"));
#endif
        /*
           DataView                  retval = unsignedlong, args = {in unsigned long byteOffset, in optional boolean littleEndian}, exceptions = {}
         */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getUint32->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getUint32()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==2)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 1);
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-3>index)
		{
			jsFValue jsval;
			retVal=slim_handle_lock(arraybufferinfo->farray);
			retVal+=arraybufferinfo->fbyteLength+index;
			retValf=(slim_word*)retVal;
			slim_handle_unlock(arraybufferinfo->farray);
			if(!littleEndian)
			{
				slim_word retVall=retValf[0];
				slim_byte *tmp=(slim_byte*)retValf;
				retVal=(slim_byte*)&retVall;
				retVal[0]=tmp[3];
				retVal[1]=tmp[2];
				retVal[2]=tmp[1];
				retVal[3]=tmp[0];
				jsval=jsFValue_NumberDoubleToValue((slim_double )retVall,(jsFState*) in_engine->fThread);
			}
			else
				jsval=jsFValue_NumberDoubleToValue((slim_double )retValf[0],(jsFState*) in_engine->fThread);
			TScriptEngine_SetReturn_value(in_engine,&jsval);
		}
		else
		{
			TScriptEngine_SetReturn_null(in_engine);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getUint32()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_getUint8(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* retVal;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
        SLIM_ENTER(DOM712_Method_getUint8);
        SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getUint8()"));
        SLIM_DP(("DOM712_Method_getUint8"));
#endif
        /*
           DataView                  retval = unsignedchar, args = {in unsigned long byteOffset}, exceptions = {}
         */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getUint8->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getUint8()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset>index)
		{
			retVal=slim_handle_lock(arraybufferinfo->farray);
			retVal+=arraybufferinfo->fbyteLength+index;
			slim_handle_unlock(arraybufferinfo->farray);
			TScriptEngine_SetReturn_long(in_engine,(slim_int) retVal[0]);
		}
		else
		{
			TScriptEngine_SetReturn_null(in_engine);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getUint8()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}



void
DOM712_Method_getUniform(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int program,location;
	slim_float *retValf;
	slim_tiny* retValt;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
	slim_handle hWebGLInstanceID,hretVal,hprogram;
	TWEBGLinstanceID* iWebGLInstanceID;
	jsFState *state;
	TJSObject self;
	TDOMObj obj;
	jsFValue fjsvalue;
	slim_int i=0,j=0;
	slim_int err,err2;
	slim_int size,type,locationLinkId;
	slim_handle hlocationProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_getUniform);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getUniform()"));
	SLIM_DP(("DOM712_Method_getUniform"));
#endif
	/*
	   WebGLRenderingContext     retval = any, args = {WebGLProgram program,  WebGLUniformLocation location}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getUniform->fArgs) {
	} else {
			SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getUniform()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetProgramValue(in_engine,0,2,in_argv,&hprogram);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{
		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	err2=GetLocationValue(in_engine,1,3, in_argv,&locationLinkId,slim_nil,slim_nil,&hlocationProgram,&type, &location,slim_nil);
	if(err2==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(!hlocationProgram)
	{
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if (err==SLIM_E_OK && err==err2)
	{
		if(hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}

	switch(type)
	{
	case WEBGL_FLOAT_VEC4:
	case WEBGL_INT_VEC4:
	case WEBGL_FLOAT_MAT2:
		size=16;
		break;
	case WEBGL_FLOAT_VEC3:
	case WEBGL_INT_VEC3:
		size=12;
		break;
	case WEBGL_FLOAT_VEC2:
	case WEBGL_INT_VEC2:
		size=8;
		break;
	case WEBGL_FLOAT_MAT4:
		size=64;
		break;
	case WEBGL_FLOAT_MAT3:
		size=36;
		break;
	case WEBGL_INT:
	case WEBGL_FLOAT:
				size=4;
				break;
	case WEBGL_BOOL_VEC4:
				size=4*4;
		break;
	case WEBGL_BOOL_VEC3:
				size=3*4;
		break;
	case WEBGL_BOOL_VEC2:
				size=2*4;
		break;
	case WEBGL_BOOL:
				size=4;
				break;
			default:
				size=4;
		break;
	}
	hretVal=slim_handle_alloc(size);
	if(!hretVal){
		TScriptEngine_SetMemoryError(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	retValf=(slim_float*)slim_handle_lock(hretVal);

	if(hprogram)
	{
		TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
		program=iprogram->fprogram;
		slim_handle_unlock(hprogram);
	}
	else
		program=0;

	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glGetUniformfv(program,location,retValf);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif

	if(type==WEBGL_SAMPLER_2D || type==WEBGL_SAMPLER_CUBE)
	{
		TDOMBindClass *bind_class;
		slim_pix window_pix;
		slim_handle hWebGLTexture;
		TWEBGLTexture* iWebGLTexture;

		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		hWebGLTexture=slim_handle_alloc(sizeof(TWEBGLTexture));
		if(!hWebGLTexture){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		obj=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLTexture, slim_nil,SLIM_DOM712_IF_WebGLTexture,slim_true);
		if (TDOMObj_IsNil(obj))
		{
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_free(hWebGLTexture);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		
		iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);
		iWebGLTexture->ftexture=(GLuint)retValf[0];
		iWebGLTexture->fisNPOT=slim_false;
		iWebGLTexture->fwidth=0;
		iWebGLTexture->fheight=0;
		iWebGLTexture->fformat=0;
		iWebGLTexture->ftype=0;
		slim_handle_unlock(hWebGLTexture);

		TDOMObj_SetWebGLObjectValue(engine_class,obj,hWebGLTexture);
		TScriptEngine_SetReturn_obj(in_engine,obj);
	}
	else
	{
		state = sii_reint_cast(jsbFThread *, in_engine->fThread);
		obj = (TDOMObj) jsFState_NewCellArrayObject(state, 0, sii_nil);
		if (!obj) {
			
		}
		self = sii_down_cast(TJSObject, obj);
		i=0;
		retValt=(slim_tiny*)retValf;
		switch(type)
		{
			case WEBGL_FLOAT_VEC4:
			case WEBGL_FLOAT_MAT2:
				{
					slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
					WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
					slim_handle harray=slim_handle_alloc(sizeof(slim_float)*4);
					slim_float* array=(slim_float*)slim_handle_lock(harray);
					slim_int i=0;
					
					if(!hinfo){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					if(!harray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_free(hinfo);
						return;
					}
					info->fbyteOffset=0;
					info->fBufferUseCnt=slim_true;
					info->fbyteLength=sizeof(slim_float)*4;
					info->fcount=4;
					info->fmaxCount=4;
					for(;i<4;i++)
					{
						array[i]=retValf[i];
					}
					info->farray=harray;
					info->fNaNarray=slim_handle_zeroalloc(sizeof(slim_float)*4);
					if(!info->fNaNarray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);;
						slim_handle_free(hinfo);
						slim_handle_free(harray);
						return;
					}
					slim_handle_unlock(hinfo);
					slim_handle_unlock(harray);
					{
						TDOMBindClass *bind_class;
						slim_pix window_pix;
						bind_class = TScriptEngineClass_GetBindClass(engine_class);
						window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
						obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_Float32Array);
						if (TDOMObj_IsNil(obj))
						{
							TScriptEngine_SetReturn_null(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							slim_handle_unlock(hretVal);
							return;
						}
						TDOMObj_SetWebGLObjectValue(engine_class,obj,hinfo);
						TScriptEngine_SetReturn_obj(in_engine,obj);
					}
				}
				break;
			case WEBGL_FLOAT_VEC3:
				{
					slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
					WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
					slim_handle harray=slim_handle_alloc(sizeof(slim_float)*3);
					slim_float* array=(slim_float*)slim_handle_lock(harray);
					slim_int i=0;
					if(!hinfo){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					if(!harray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_free(hinfo);
						return;
					}
					info->fbyteOffset=0;
					info->fBufferUseCnt=slim_true;
					info->fbyteLength=sizeof(slim_float)*3;
					info->fcount=3;
					info->fmaxCount=3;
					for(;i<3;i++)
					{
						array[i]=retValf[i];
					}
					info->farray=harray;
					info->fNaNarray=slim_handle_zeroalloc(sizeof(slim_float)*3);
					if(!info->fNaNarray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);;
						slim_handle_free(hinfo);
						slim_handle_free(harray);
						return;
					}
					slim_handle_unlock(hinfo);
					slim_handle_unlock(harray);
					{
						TDOMBindClass *bind_class;
						slim_pix window_pix;
						bind_class = TScriptEngineClass_GetBindClass(engine_class);
						window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
						obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_Float32Array);
						if (TDOMObj_IsNil(obj))
						{
							TScriptEngine_SetReturn_null(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							slim_handle_unlock(hretVal);
							return;
						}
						TDOMObj_SetWebGLObjectValue(engine_class,obj,hinfo);
						TScriptEngine_SetReturn_obj(in_engine,obj);
					}
				}
				break;
			case WEBGL_FLOAT_VEC2:
				{
					slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
					WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
					slim_handle harray=slim_handle_alloc(sizeof(slim_float)*2);
					slim_float* array=(slim_float*)slim_handle_lock(harray);
					slim_int i=0;
					if(!hinfo){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					if(!harray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_free(hinfo);
						return;
					}
					info->fbyteOffset=0;
					info->fBufferUseCnt=slim_true;
					info->fbyteLength=sizeof(slim_float)*2;
					info->fcount=2;
					info->fmaxCount=2;
					for(;i<2;i++)
					{
						array[i]=retValf[i];
					}
					info->farray=harray;
					info->fNaNarray=slim_handle_zeroalloc(sizeof(slim_float)*2);
					if(!info->fNaNarray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);;
						slim_handle_free(hinfo);
						slim_handle_free(harray);
						return;
					}
					slim_handle_unlock(hinfo);
					slim_handle_unlock(harray);
					{
						TDOMBindClass *bind_class;
						slim_pix window_pix;
						bind_class = TScriptEngineClass_GetBindClass(engine_class);
						window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
						obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_Float32Array);
						if (TDOMObj_IsNil(obj))
						{
							TScriptEngine_SetReturn_null(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							slim_handle_unlock(hretVal);
							return;
						}
						TDOMObj_SetWebGLObjectValue(engine_class,obj,hinfo);
						TScriptEngine_SetReturn_obj(in_engine,obj);
					}
				}
				break;
			case WEBGL_FLOAT:
				{
					jsFValue retValuef=jsFValue_NumberDoubleToValue((slim_double )retValf[0],(jsFState*) in_engine->fThread);
					TScriptEngine_SetReturn_value(in_engine,&retValuef);
				}
				break;
			case WEBGL_FLOAT_MAT4:
				{
					slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
					WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
					slim_handle harray=slim_handle_alloc(sizeof(slim_float)*16);
					slim_float* array=(slim_float*)slim_handle_lock(harray);
					slim_int i=0;
					if(!hinfo){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					if(!harray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_free(hinfo);
						return;
					}
					info->fbyteOffset=0;
					info->fBufferUseCnt=slim_true;
					info->fbyteLength=sizeof(slim_float)*16;
					info->fcount=16;
					info->fmaxCount=16;
					for(;i<16;i++)
					{
						array[i]=retValf[i];
					}
					info->farray=harray;
					info->fNaNarray=slim_handle_zeroalloc(sizeof(slim_float)*16);
					if(!info->fNaNarray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);;
						slim_handle_free(hinfo);
						slim_handle_free(harray);
						return;
					}
					slim_handle_unlock(hinfo);
					slim_handle_unlock(harray);
					{
						TDOMBindClass *bind_class;
						slim_pix window_pix;
						bind_class = TScriptEngineClass_GetBindClass(engine_class);
						window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
						obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_Float32Array);
						if (TDOMObj_IsNil(obj))
						{
							TScriptEngine_SetReturn_null(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							slim_handle_unlock(hretVal);
							return;
						}
						TDOMObj_SetWebGLObjectValue(engine_class,obj,hinfo);
						TScriptEngine_SetReturn_obj(in_engine,obj);
					}
				}
				break;
			case WEBGL_FLOAT_MAT3:
				{
					slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
					WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
					slim_handle harray=slim_handle_alloc(sizeof(slim_float)*9);
					slim_float* array=(slim_float*)slim_handle_lock(harray);
					slim_int i=0;
					if(!hinfo){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					if(!harray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_free(hinfo);
						return;
					}
					info->fbyteOffset=0;
					info->fBufferUseCnt=slim_true;
					info->fbyteLength=sizeof(slim_float)*9;
					info->fcount=9;
					info->fmaxCount=9;
					for(;i<9;i++)
					{
						array[i]=retValf[i];
					}
					info->farray=harray;
					info->fNaNarray=slim_handle_zeroalloc(sizeof(slim_float)*9);
					if(!info->fNaNarray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);;
						slim_handle_free(hinfo);
						slim_handle_free(harray);
						return;
					}
					slim_handle_unlock(hinfo);
					slim_handle_unlock(harray);
					{
						TDOMBindClass *bind_class;
						slim_pix window_pix;
						bind_class = TScriptEngineClass_GetBindClass(engine_class);
						window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
						obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_Float32Array);
						if (TDOMObj_IsNil(obj))
						{
							TScriptEngine_SetReturn_null(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							slim_handle_unlock(hretVal);
							return;
						}
						TDOMObj_SetWebGLObjectValue(engine_class,obj,hinfo);
						TScriptEngine_SetReturn_obj(in_engine,obj);
					}
				}
				break;
			case WEBGL_INT_VEC4:
				{
					slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
					WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
					slim_handle harray=slim_handle_alloc(sizeof(slim_int)*4);
					slim_int* array=(slim_int*)slim_handle_lock(harray);
					slim_int i=0;
					if(!hinfo){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					if(!harray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_free(hinfo);
						return;
					}
					info->fbyteOffset=0;
					info->fBufferUseCnt=slim_true;
					info->fbyteLength=sizeof(slim_int)*4;
					info->fcount=4;
					info->fmaxCount=4;
					for(;i<4;i++)
					{
						array[i]=(slim_int)retValf[i];
					}
					info->farray=harray;
					slim_handle_unlock(hinfo);
					slim_handle_unlock(harray);
					{
						TDOMBindClass *bind_class;
						slim_pix window_pix;
						bind_class = TScriptEngineClass_GetBindClass(engine_class);
						window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
						obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_Int32Array);
						if (TDOMObj_IsNil(obj))
						{
							TScriptEngine_SetReturn_null(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							slim_handle_unlock(hretVal);
							return;
						}
						TDOMObj_SetWebGLObjectValue(engine_class,obj,hinfo);
						TScriptEngine_SetReturn_obj(in_engine,obj);
					}
				}
				break;
			case WEBGL_INT_VEC3:
				{
					slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
					WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
					slim_handle harray=slim_handle_alloc(sizeof(slim_int)*3);
					slim_int* array=(slim_int*)slim_handle_lock(harray);
					slim_int i=0;
					if(!hinfo){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					if(!harray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_free(hinfo);
						return;
					}
					info->fbyteOffset=0;
					info->fBufferUseCnt=slim_true;
					info->fbyteLength=sizeof(slim_int)*3;
					info->fcount=3;
					info->fmaxCount=3;
					for(;i<3;i++)
					{
						array[i]=(slim_int)retValf[i];
					}
					info->farray=harray;
					slim_handle_unlock(hinfo);
					slim_handle_unlock(harray);
					{
						TDOMBindClass *bind_class;
						slim_pix window_pix;
						bind_class = TScriptEngineClass_GetBindClass(engine_class);
						window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
						obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_Int32Array);
						if (TDOMObj_IsNil(obj))
						{
							TScriptEngine_SetReturn_null(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							slim_handle_unlock(hretVal);
							return;
						}
						TDOMObj_SetWebGLObjectValue(engine_class,obj,hinfo);
						TScriptEngine_SetReturn_obj(in_engine,obj);
					}
				}
				break;
			case WEBGL_INT_VEC2:
				{
					slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
					WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
					slim_handle harray=slim_handle_alloc(sizeof(slim_int)*2);
					slim_int* array=(slim_int*)slim_handle_lock(harray);
					slim_int i=0;
					if(!hinfo){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					if(!harray){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_free(hinfo);
						return;
					}
					info->fbyteOffset=0;
					info->fBufferUseCnt=slim_true;
					info->fbyteLength=sizeof(slim_int)*2;
					info->fcount=2;
					info->fmaxCount=2;
					for(;i<2;i++)
					{
						array[i]=(slim_int)retValf[i];
					}
					info->farray=harray;
					slim_handle_unlock(hinfo);
					slim_handle_unlock(harray);
					{
						TDOMBindClass *bind_class;
						slim_pix window_pix;
						bind_class = TScriptEngineClass_GetBindClass(engine_class);
						window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
						obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_Int32Array);
						if (TDOMObj_IsNil(obj))
						{
							TScriptEngine_SetReturn_null(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							slim_handle_unlock(hretVal);
							return;
						}
						TDOMObj_SetWebGLObjectValue(engine_class,obj,hinfo);
						TScriptEngine_SetReturn_obj(in_engine,obj);
					}
				}
				break;
			case WEBGL_INT:
				TScriptEngine_SetReturn_long(in_engine,(slim_int) retValf[0]);
				break;
			case WEBGL_BOOL_VEC4:
				fjsvalue=jsFValue_ValueOfBoolean(retValt[i]);
				jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, i,fjsvalue );
				i++;
			case WEBGL_BOOL_VEC3:
				fjsvalue=jsFValue_ValueOfBoolean(retValt[i]);
				jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, i,fjsvalue );
				i++;
			case WEBGL_BOOL_VEC2:
				fjsvalue=jsFValue_ValueOfBoolean(retValt[i]);
				jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, i,fjsvalue );
				i++;
			case WEBGL_BOOL:
				fjsvalue=jsFValue_ValueOfBoolean(retValt[i]);
				jsFCellArrayObject_PutByIndex(sii_reint_cast(jsFCellObject *, obj), state, i,fjsvalue );
				TScriptEngine_SetReturn_obj(in_engine,(TDOMObj)obj);
				break;
			default:
				TScriptEngine_SetReturn_null(in_engine);
				break;
		}
	}
	slim_handle_unlock(hWebGLInstanceID);
	slim_handle_unlock(hretVal);
	slim_handle_free(hretVal);
	}
	else
		TScriptEngine_SetReturn_null(in_engine);

#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getUniform()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getUniformLocation(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    GLuint program;
    TDOMObj uniformLocation;
    slim_int uniformLocationpeer;
    TDOMString name;
	slim_handle hWebGLInstanceID,hUniform,hprogram;

	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLUniform* iUniform;
	slim_int activeUniformsCount,maxLen;
	slim_char* val_str, *namestr;
	slim_int i=0;
	GLuint type;
	GLint size;
	slim_int offset=0;
	slim_int nameOffStart=0,nameOffEnd=0;
	slim_int val_str_len=0;
	slim_int linkId;
	slim_int err , length;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getUniformLocation);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getUniformLocation()"));
    SLIM_DP(("DOM712_Method_getUniformLocation"));
#endif
    /*
       WebGLRenderingContext     retval = WebGLUniformLocation, args = {WebGLProgram program,  DOMString name}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getUniformLocation->fArgs) {} 
	else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getUniformLocation()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetProgramValue(in_engine,0,2,in_argv,&hprogram);
	if(err==SLIM_E_EXCEPTION)
	{
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{
		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	else if(err==SLIM_E_OK)
	{
		if(hprogram)
		{
			TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
			if(hWebGLInstanceID!=iprogram->fparent)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hprogram);
				TScriptEngine_SetReturn_null(in_engine);
				return;
			}
			program=iprogram->fprogram;
			linkId=iprogram->flinkId;
			slim_handle_unlock(hprogram);
		}
		else 
		{
			program=0;
			linkId=0;
		}
		/*Get name: */
		name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}

		namestr=TDOMString_Lock(name);
		{
			slim_int i=0;

			for(;i<name->fLength;i++)
			{
				if(namestr[i]=='\"' || namestr[i]=='$' || namestr[i]=='@' || namestr[i]=='\\' || namestr[i]=='\'' || namestr[i]=='`')
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
					slim_handle_unlock(hWebGLInstanceID);
					TDOMString_Unlock(name);
					TDOMString_Delete(name);
					
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
			}

		}
		
		//slim_int ret=-1;
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		uniformLocationpeer = glGetUniformLocation(program,(GLchar*)namestr);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		if(uniformLocationpeer==-1)
		{
			slim_handle_unlock(hWebGLInstanceID);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		hUniform=slim_handle_alloc(sizeof(TWEBGLUniform));
		if(!hUniform){
			TScriptEngine_SetMemoryError(in_engine);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		iUniform=(TWEBGLUniform*)slim_handle_lock(hUniform);
		iUniform->location=uniformLocationpeer;
		iUniform->flinkId=linkId;

		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		uniformLocation=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hUniform, slim_nil,SLIM_DOM712_IF_WebGLUniformLocation,slim_true);
		if (TDOMObj_IsNil(uniformLocation))
		{
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_unlock(hUniform);
			slim_handle_free(hUniform);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		
		while(namestr[i]!=0)
		{
			if(namestr[i]=='[')
			{
				nameOffStart=i+1;
			}
			else if(namestr[i]==']')
			{
				nameOffEnd=i;
			}
			i++;
		}
		if(nameOffEnd>nameOffStart)
		{
			String_ToInt(namestr+nameOffStart,nameOffEnd-nameOffStart,&offset);
		}
		val_str_len=i;
		glGetProgramiv(program,WEBGL_ACTIVE_UNIFORMS,&activeUniformsCount);
		glGetProgramiv(program,WEBGL_ACTIVE_UNIFORM_MAX_LENGTH,&maxLen);
		if(maxLen<0)
			maxLen=150;
		val_str=slim_memory_zeroalloc(sizeof(slim_char*)*(maxLen+3));
		if(!val_str){
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		//val_str=slim_handle_lock(strhandle);
		//slim_memset(val_str,0,maxLen+3);
		for(i=0;i<activeUniformsCount;i++)
		{

			slim_int uniformLocationtemp;
			glGetProgramiv(program,GL_ACTIVE_UNIFORM_MAX_LENGTH,&length);	
			glGetActiveUniform(program,(GLuint)i,length,slim_nil,&size,&type,(GLchar*)val_str);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			uniformLocationtemp = glGetUniformLocation(program,(GLchar*)val_str);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			if(uniformLocationtemp==(uniformLocationpeer-offset))
				break;
		}
		iUniform->fprogram=hprogram;
		iUniform->ftype=type;
		iUniform->foffset=offset;
		iUniform->farraySize=size;
		switch(type)
		{
		case WEBGL_FLOAT_VEC4:
		case WEBGL_INT_VEC4:
		case WEBGL_FLOAT_MAT2:
			size=16;
			break;
		case WEBGL_FLOAT_VEC3:
		case WEBGL_INT_VEC3:
			size=12;
			break;
		case WEBGL_FLOAT_VEC2:
		case WEBGL_INT_VEC2:
			size=8;
			break;
		case WEBGL_FLOAT_MAT4:
			size=64;
			break;
		case WEBGL_FLOAT_MAT3:
			size=36;
			break;
		case WEBGL_INT:
		case WEBGL_FLOAT:
		case WEBGL_BOOL_VEC4:
			size=4;
			break;
		case WEBGL_BOOL_VEC3:
			size=3;
			break;
		case WEBGL_BOOL_VEC2:
			size=2;
			break;
		case WEBGL_BOOL:
			size=1;
			break;
		}
		iUniform->fsize=size;
		slim_memory_free(val_str);
		slim_handle_unlock(hUniform);
		
		TDOMObj_SetWebGLObjectValue(engine_class,uniformLocation,hUniform);
		TScriptEngine_SetReturn_obj(in_engine,uniformLocation);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getUniformLocation()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getVertexAttrib(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int index,pname;
	slim_int vali[4];
	slim_float valf[4];
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
        SLIM_ENTER(DOM712_Method_getVertexAttrib);
        SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getVertexAttrib()"));
        SLIM_DP(("DOM712_Method_getVertexAttrib"));
#endif
        /*
           WebGLRenderingContext     retval = any, args = {unsigned long index,  unsigned long pname}, exceptions = {}
         */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getVertexAttrib->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getVertexAttrib()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
        if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                return;
	}
        if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &pname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                return;
	}
		
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glGetVertexAttribiv(index,pname,vali);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	if(pname==WEBGL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)
	{
		TDOMBindClass *bind_class;
		slim_pix window_pix;
		slim_handle hWebGLBufferInstance;
		TWEBGLBufferInstance* iWebGLBufferInstance;
		TDOMObj buffer;
		hWebGLBufferInstance=slim_handle_zeroalloc(sizeof(TWEBGLBufferInstance));
		if(!hWebGLBufferInstance){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		buffer=TDOMBind_CreateWebGLObj(bind_class, in_engine, window_pix, hWebGLBufferInstance, slim_nil,SLIM_DOM712_IF_WebGLBuffer,slim_true);
		if (TDOMObj_IsNil(buffer))
		{
			TScriptEngine_SetReturn_null(in_engine);
			slim_handle_free(hWebGLBufferInstance);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		iWebGLBufferInstance=(TWEBGLBufferInstance*)slim_handle_lock(hWebGLBufferInstance);
		iWebGLBufferInstance->fbindType=WEBGL_ARRAY_BUFFER;
		iWebGLBufferInstance->fbufferid=vali[0];
		iWebGLBufferInstance->fparent=hWebGLInstanceID;
		slim_handle_unlock(hWebGLBufferInstance);

		TDOMObj_SetWebGLObjectValue(engine_class,buffer,hWebGLBufferInstance);
		TScriptEngine_SetReturn_obj(in_engine,buffer);
	}
	else if(pname==WEBGL_VERTEX_ATTRIB_ARRAY_ENABLED || pname==WEBGL_VERTEX_ATTRIB_ARRAY_NORMALIZED)
	{
		TScriptEngine_SetReturn_boolean(in_engine,vali[0]);	
	}
	else if(pname==WEBGL_VERTEX_ATTRIB_ARRAY_SIZE || pname==WEBGL_VERTEX_ATTRIB_ARRAY_STRIDE || pname==WEBGL_VERTEX_ATTRIB_ARRAY_TYPE)
	{
		TScriptEngine_SetReturn_long(in_engine,vali[0]);	
	}
	else if(pname==WEBGL_CURRENT_VERTEX_ATTRIB)
	{
		
		TDOMObj out_obj;
		slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
		WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
		slim_float* iarray;	
		
		if(!hinfo){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hinfo);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		glGetVertexAttribfv(index,pname,valf);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif		
	
		info->fbyteLength=16;
		info->fcount=4;
		info->fmaxCount=4;
		info->fbyteOffset=0;
		info->farray=slim_handle_alloc(sizeof(slim_float)*4);
		if(!info->farray){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		info->fNaNarray=slim_handle_zeroalloc(sizeof(slim_float)*4);
		if(!info->fNaNarray){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			slim_handle_free(info->farray);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		iarray=(slim_float*)slim_handle_lock(info->farray);
		iarray[0]=valf[0];
		iarray[1]=valf[1];
		iarray[2]=valf[2];		
		iarray[3]=valf[3];
		slim_handle_unlock(info->farray);
		slim_handle_unlock(hinfo);
		{
			TDOMBindClass *bind_class;
			slim_pix window_pix;
			bind_class = TScriptEngineClass_GetBindClass(engine_class);
			window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
			out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_Float32Array);
			
			TDOMObj_SetWebGLObjectValue(engine_class,out_obj,hinfo);
			TScriptEngine_SetReturn_obj(in_engine,out_obj);
		}
	}
	else
	{
		TScriptEngine_SetReturn_null(in_engine);
	}
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getVertexAttrib()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_getVertexAttribOffset(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int index,pname,retVal;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_getVertexAttribOffset);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getVertexAttribOffset()"));
    SLIM_DP(("DOM712_Method_getVertexAttribOffset"));
#endif
    /*
       WebGLRenderingContext     retval = long, args = {unsigned long index,  unsigned long pname}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_getVertexAttribOffset->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getVertexAttribOffset()");
	}

    #ifdef SLIM_CONFIG_USE_WEBGL
        if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                return;
	}
        if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &pname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glGetVertexAttribPointerv(index, pname, (slim_int**)(&retVal));
	slim_handle_unlock(hWebGLInstanceID);

    TScriptEngine_SetReturn_long(in_engine,retVal);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getVertexAttribOffset()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_hint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target,mode;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_hint);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hint()"));
    SLIM_DP(("DOM712_Method_hint"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long target,  unsigned long mode}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_hint->fArgs) {
	} else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "hint()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &mode)) {
		TScriptEngine_SetReturn_void(in_engine);
        return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch(target){
	case WEBGL_GENERATE_MIPMAP_HINT:
		break;
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	switch(mode){
	case WEBGL_FASTEST:
	case WEBGL_NICEST:
	case WEBGL_DONT_CARE:
		break;
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glHint(target,mode);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "hint()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_initWebGLContextEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM712_Method_initWebGLContextEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method initWebGLContextEvent()"));
    SLIM_DP(("DOM712_Method_initWebGLContextEvent"));
    /*
       WebGLContextEvent         retval = void, args = {in DOMString typeArg, in boolean canBubbleArg, in boolean cancelableArg, in DOMString statusMessageArg}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_initWebGLContextEvent->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "initWebGLContextEvent()");
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "initWebGLContextEvent()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM712_Method_isBuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int buffer,retVal;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
	slim_handle hWebGLInstanceID,hWebGLBufferInstance;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLBufferInstance* iWebGLBufferInstance;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_isBuffer);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isBuffer()"));
    SLIM_DP(("DOM712_Method_isBuffer"));
#endif
    /*
       WebGLRenderingContext     retval = boolean, args = {WebGLBuffer buffer}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_isBuffer->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isBuffer()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get buffer value: */
    err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
    
    iftype = TDOMObj_GetInterface(engine_class, element_obj);

    
    if (SLIM_DOM712_IF_WebGLBuffer!=iftype) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	
    hWebGLBufferInstance= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iWebGLBufferInstance=(TWEBGLBufferInstance*)slim_handle_lock(hWebGLBufferInstance);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	buffer=iWebGLBufferInstance->fbufferid;
	if(iWebGLBufferInstance->fparent!=hWebGLInstanceID)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		slim_handle_unlock(hWebGLInstanceID);
		slim_handle_unlock(hWebGLBufferInstance);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	slim_handle_unlock(hWebGLBufferInstance);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	retVal = glIsBuffer(buffer);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_boolean(in_engine,retVal);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isBuffer()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_isContextLost(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_isContextLost);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isContextLost()"));
    SLIM_DP(("DOM712_Method_isContextLost"));
#endif
    /*
       WebGLRenderingContext     retval = boolean, args = {}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_isContextLost->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isContextLost()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
    TScriptEngine_SetReturn_boolean(in_engine,webGLisContextLostPeer(iWebGLInstanceID));
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isContextLost()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_isEnabled(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int parameter,ret;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_isEnabled);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isEnabled()"));
    SLIM_DP(("DOM712_Method_isEnabled"));
#endif
    /*
       WebGLRenderingContext     retval = boolean, args = {unsigned long cap}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_isEnabled->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isEnabled()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &parameter)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch(parameter){
	case WEBGL_BLEND:
	case WEBGL_CULL_FACE:
	case WEBGL_DEPTH_TEST:
	case WEBGL_DITHER:
	case WEBGL_POLYGON_OFFSET_FILL:
	case WEBGL_SAMPLE_ALPHA_TO_COVERAGE:
	case WEBGL_SAMPLE_COVERAGE:
	case WEBGL_SCISSOR_TEST:
	case WEBGL_STENCIL_TEST:
		break;
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	ret = glIsEnabled(parameter);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
    TScriptEngine_SetReturn_boolean(in_engine,ret);
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isEnabled()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_isFramebuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    GLuint buffer;
    slim_int err;
	slim_int ret;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle parent;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_isFramebuffer);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isFramebuffer()"));
    SLIM_DP(("DOM712_Method_isFramebuffer"));
#endif
    /*
       WebGLRenderingContext     retval = boolean, args = {WebGLFramebuffer framebuffer}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_isFramebuffer->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isFramebuffer()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get buffer value: */
	err=GetFramebufferValue(in_engine,0,1,in_argv,&buffer,slim_nil,slim_nil,slim_nil,slim_nil,&parent);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	if(err==SLIM_E_OK)
	{
        hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		if(hWebGLInstanceID!=parent)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
	
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		ret = glIsFramebuffer(buffer);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
        TScriptEngine_SetReturn_boolean(in_engine,ret);
		slim_handle_unlock(hWebGLInstanceID);
	}
	else
	{
		TScriptEngine_SetReturn_void(in_engine);
	}
#else
        /* Ugh!: N/A */
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isFramebuffer()");
        TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_isProgram(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
	slim_int ret;
	slim_handle hWebGLInstanceID,hWebGLProgram;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLProgram* iWebGLProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_isProgram);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isProgram()"));
    SLIM_DP(("DOM712_Method_isProgram"));
#endif
    /*
       WebGLRenderingContext     retval = boolean, args = {WebGLProgram program}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_isProgram->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isProgram()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get program value: */
    err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
    
    iftype = TDOMObj_GetInterface(engine_class, element_obj);

   
    if (SLIM_DOM712_IF_WebGLProgram!=iftype) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
    hWebGLProgram=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iWebGLProgram=(TWEBGLProgram*)slim_handle_lock(hWebGLProgram);
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iWebGLProgram->fremoved)
		ret=slim_false;
	else
	{
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		ret = glIsProgram(iWebGLProgram->fprogram);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	slim_handle_unlock(hWebGLProgram);  
    TScriptEngine_SetReturn_boolean(in_engine,ret);
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isProgram()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_isRenderbuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    GLuint renderBuffer;
    slim_int err,ret;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle parent;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_isRenderbuffer);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isRenderbuffer()"));
    SLIM_DP(("DOM712_Method_isRenderbuffer"));
#endif
    /*
       WebGLRenderingContext     retval = boolean, args = {WebGLRenderbuffer renderbuffer}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_isRenderbuffer->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isRenderbuffer()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get renderBuffer value: */
	err=GetRenderBufferValue(in_engine,0,1,in_argv,&renderBuffer,slim_nil,slim_nil,slim_nil,&parent);

	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(hWebGLInstanceID!=parent)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	ret = glIsRenderbuffer(renderBuffer);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
    TScriptEngine_SetReturn_boolean(in_engine,ret);
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isRenderbuffer()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_isShader(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int shader;
    slim_int err;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle parent,hshader;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_isShader);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isShader()"));
    SLIM_DP(("DOM712_Method_isShader"));
#endif
    /*
       WebGLRenderingContext     retval = boolean, args = {WebGLShader shader}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_isShader->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isShader()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	err=GetShaderValue(in_engine,0,1,in_argv,&shader,&hshader,&parent,slim_nil);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	else if(err==SLIM_E_OK)
	{
		hWebGLInstanceID=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		if(hWebGLInstanceID!=parent)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		if(hshader)
		{
			TWEBGLShader* ishader=slim_handle_lock(hshader);
			if(ishader->fremoved)
				TScriptEngine_SetReturn_boolean(in_engine,slim_false);
			else
				TScriptEngine_SetReturn_boolean(in_engine,slim_true);
			slim_handle_unlock(hshader);
		}
		else
		{
			TScriptEngine_SetReturn_boolean(in_engine,slim_false);
		}
		
		slim_handle_unlock(hWebGLInstanceID);
	}
	else if (err==SLIM_E_NOTSUPPORTED)
	{
		TScriptEngine_SetReturn_boolean(in_engine,slim_false);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isShader()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_isTexture(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    GLuint texture;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err,ret;
	slim_handle hWebGLInstanceID,hWebGLTexture;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLTexture* iWebGLTexture;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_isTexture);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isTexture()"));
	SLIM_DP(("DOM712_Method_isTexture"));
#endif
    /*
       WebGLRenderingContext     retval = boolean, args = {WebGLTexture texture}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_isTexture->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isTexture()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get texture value: */
    err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
	}
    
    iftype = TDOMObj_GetInterface(engine_class, element_obj);

    
    if (SLIM_DOM712_IF_WebGLTexture!=iftype) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
	}
	hWebGLTexture= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);
	texture=iWebGLTexture->ftexture;
	slim_handle_unlock(hWebGLTexture);
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	ret = glIsTexture(texture);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
    TScriptEngine_SetReturn_boolean(in_engine,ret);
	slim_handle_unlock(hWebGLInstanceID);
#else
/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isTexture()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_lineWidth(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_double width;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_lineWidth);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method lineWidth()"));
    SLIM_DP(("DOM712_Method_lineWidth"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {float width}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_lineWidth->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "lineWidth()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &width,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glLineWidth((GLfloat)width);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "lineWidth()");
	TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_linkProgram(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    GLuint program;
	slim_handle hWebGLInstanceID,hprogram;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int linkid;
	slim_int err;
	slim_int count=0;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_linkProgram);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method linkProgram()"));
    SLIM_DP(("DOM712_Method_linkProgram"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {WebGLProgram program}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_linkProgram->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "linkProgram()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get Program value: */
	err=GetProgramValue(in_engine,0,1,in_argv,&hprogram);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	if(err==SLIM_E_NOTSUPPORTED)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
 		return;
	}
	else
	{
		if(hprogram)
		{
			TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
			slim_int i;
			slim_int * locations;
			slim_char* str;
			slim_handle hstr;
			slim_int size,len=0,maxLen;
			GLuint type;
			
			if(hWebGLInstanceID!=iprogram->fparent)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hprogram);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			if(iprogram->fremoved)
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hprogram);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			program=iprogram->fprogram;
			iprogram->flinkId++;
			linkid=iprogram->flinkId;
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			if(iprogram->fAScount)
			{
				slim_handle* shaders=slim_handle_lock(iprogram->fASList);
				slim_int i;
				TWEBGLShader* ishader;
				for(i=0;i<iprogram->fAScount;i++)
				{
					ishader=(TWEBGLShader*)slim_handle_lock(shaders[i]);

					if(!ishader->fcompiled)
					{
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
						slim_handle_unlock(shaders[i]);
						slim_handle_unlock(iprogram->fASList);
						slim_handle_unlock(hWebGLInstanceID);
						slim_handle_unlock(hprogram);
						TScriptEngine_SetReturn_void(in_engine);
						return;
					}
					slim_handle_unlock(shaders[i]);
				}
				slim_handle_unlock(iprogram->fASList);

			}

			glLinkProgram(program);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			if(iprogram->fAAcount)
				slim_handle_free(iprogram->fAAList);
			glGetProgramiv(program,WEBGL_ACTIVE_ATTRIBUTES,&(iprogram->fAAcount));
			iprogram->fAAList=slim_handle_alloc(iprogram->fAAcount*sizeof(slim_int));
			if(!iprogram->fAAList){
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hprogram);
				return;
			}
			locations=(slim_int*)slim_handle_lock(iprogram->fAAList);
			
			glGetProgramiv(program,WEBGL_ACTIVE_ATTRIBUTE_MAX_LENGTH,&maxLen);
			hstr=slim_handle_alloc(sizeof(slim_char)*(maxLen+1));
			if(!iprogram->fAAList){
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hprogram);
				slim_handle_free(iprogram->fAAList);
				return;
			}
			str=(slim_char*)slim_handle_lock(hstr);
			

			for(i=0;i<iprogram->fAAcount;i++)
			{
				if(maxLen>0)
				{
					glGetActiveAttrib(program,i,maxLen,&len,&size,&type,(GLchar*)str);						
#ifdef SLIM_CONFIG_DEBUG_WEBGL
					checkError();
#endif	
				}
				if(len>maxLen)
					len=maxLen;
				str[len]=(slim_char)slim_nil;
				locations[i] = glGetAttribLocation(program,(GLchar*)str);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
			}
			slim_handle_unlock(iprogram->fAAList);
			slim_handle_unlock(hstr);
			slim_handle_free(hstr);
			slim_handle_unlock(hprogram);
		}
		else 
		{
			program=0;
			linkid=0;
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glLinkProgram(program);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif

		}
		
		if(iWebGLInstanceID->fcurrentProgram==hprogram)
		{
			iWebGLInstanceID->fcurrentLinkId=linkid;
		}
		glGetProgramiv(program,WEBGL_ATTACHED_SHADERS,&count);
		if(count<1)
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		}
		else
			TScriptEngine_SetReturn_boolean(in_engine,slim_true);

	}
	slim_handle_unlock(hWebGLInstanceID);        
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "linkProgram()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_pixelStorei(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int pname,param;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_pixelStorei);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method pixelStorei()"));
    SLIM_DP(("DOM712_Method_pixelStorei"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long pname,  long param}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_pixelStorei->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "pixelStorei()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &pname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &param)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch(pname)
	{
		case WEBGL_UNPACK_COLORSPACE_CONVERSION_WEBGL:
			iWebGLInstanceID->fpixelStoreiUCCW=param;
			break;
		case WEBGL_UNPACK_FLIP_Y_WEBGL:
			iWebGLInstanceID->fpixelStoreiUFYW=param;
			break;
		case WEBGL_UNPACK_PREMULTIPLY_ALPHA_WEBGL:
			iWebGLInstanceID->fpixelStoreiUPAW=param;
			break;
		case WEBGL_UNPACK_ALIGNMENT:
		case WEBGL_PACK_ALIGNMENT:
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glPixelStorei(pname,param);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			break;
		default:
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
	}
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "pixelStorei()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_polygonOffset(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_double factor,units;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_polygonOffset);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method polygonOffset()"));
    SLIM_DP(("DOM712_Method_polygonOffset"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {float factor,  float units}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_polygonOffset->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "polygonOffset()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &factor,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &units,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glPolygonOffset((slim_float)factor,(slim_float)units);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "polygonOffset()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_readPixels(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int x,y,width,height,format,type;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
    slim_handle hinfo;
    slim_byte *array;
    WebGLArrayInfo *info;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_bool invalidFormat;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_readPixels);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method readPixels()"));
    SLIM_DP(("DOM712_Method_readPixels"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {long x,  long y,  long width,  long height, unsigned long format,  unsigned long type,  ArrayBufferView pixels}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_readPixels->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "readPixels()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &x)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &y)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &width)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &height)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &format)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 5, &type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
    iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(width<0 || height<0)
		goto invalid_value;
	invalidFormat=slim_false;
	switch(format)
	{
		case WEBGL_RGBA:
			if(type==WEBGL_UNSIGNED_SHORT_5_5_5_1 || type==WEBGL_UNSIGNED_SHORT_4_4_4_4)
				goto invalid_operation;
			break;
		case WEBGL_RGB:
			if(type==WEBGL_UNSIGNED_SHORT_5_6_5)
				goto invalid_operation;
		case WEBGL_ALPHA:
			if(type==WEBGL_UNSIGNED_BYTE)
				goto invalid_operation;
			break;
		case WEBGL_LUMINANCE:
		case WEBGL_LUMINANCE_ALPHA:
			if(type==WEBGL_UNSIGNED_BYTE)
				goto invalid_enum;
			break;
		default:
			invalidFormat=slim_true;
	}
	switch(type)
	{
		case WEBGL_UNSIGNED_BYTE:
		case WEBGL_UNSIGNED_SHORT_5_6_5:
		case WEBGL_UNSIGNED_SHORT_4_4_4_4:
		case WEBGL_UNSIGNED_SHORT_5_5_5_1:
			if(invalidFormat)
				goto invalid_enum;
			break;
		default:
			if(invalidFormat)
				goto invalid_operation;
			else
				goto invalid_enum;
	}

	if(iWebGLInstanceID->fframeInvalidOp)
		goto invalid_framebufferOperation;

	/*Get TypedArray value: */
	err = TDOMArgs_GetDOMObj(in_argv, 6, &element_obj);
	if (err != SLIM_E_OK || !element_obj)
			goto invalid_value;

	iftype = TDOMObj_GetInterface(engine_class, element_obj);
	if (!isWebGLArray(iftype)){
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

	switch(type)
	{
		case WEBGL_UNSIGNED_BYTE:
			if(iftype==SLIM_DOM712_IF_Uint8Array)
				break;
		case WEBGL_UNSIGNED_SHORT_5_6_5:
		case WEBGL_UNSIGNED_SHORT_4_4_4_4:
		case WEBGL_UNSIGNED_SHORT_5_5_5_1:
			if(iftype==SLIM_DOM712_IF_Uint16Array)
				break;
		default:
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
	}
	
	{
		slim_int formatsize=2;
		if (type==WEBGL_UNSIGNED_BYTE)
		{
			if(format==WEBGL_RGB)
				formatsize=3;
			else if(format==WEBGL_RGBA)
				formatsize=4;
			else if(format==WEBGL_LUMINANCE_ALPHA)
				formatsize=2;
			else if(format==WEBGL_LUMINANCE)
				formatsize=1;
			else if(format==WEBGL_ALPHA)
				formatsize=1;
		}
		hinfo= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
        info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
        array=(slim_byte*)slim_handle_lock(info->farray);

		if(width*height*formatsize<=info->fbyteLength){

		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glReadPixels(x,y,width,height,format,type,(slim_opaque)(array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
		}
		else
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);

        slim_handle_unlock(info->farray);
        slim_handle_unlock(hinfo);
	}
	goto end;
invalid_value:
	webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
	goto end;
invalid_framebufferOperation:
	webGLsetError(iWebGLInstanceID,WEBGL_INVALID_FRAMEBUFFER_OPERATION);
	goto end;
invalid_operation:
	webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
	goto end;
invalid_enum:
	webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
end:
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "readPixels()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_renderbufferStorage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target,internalformat,width,height;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLRnrBuffInstance* iWebGLRenderInstance;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_renderbufferStorage);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method renderbufferStorage()"));
    SLIM_DP(("DOM712_Method_renderbufferStorage"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long target,  unsigned long internalformat, long width,  long height}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_renderbufferStorage->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "renderbufferStorage()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &internalformat)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &width)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &height)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(width<0 || height<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);			
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	iWebGLRenderInstance=(TWEBGLRnrBuffInstance*)slim_handle_lock(iWebGLInstanceID->fcurrentRenderBuffer);
	if( (iWebGLRenderInstance->fattachment==WEBGL_DEPTH_ATTACHMENT && internalformat!=WEBGL_DEPTH_COMPONENT16) ||
		(iWebGLRenderInstance->fattachment==WEBGL_STENCIL_ATTACHMENT && internalformat!=WEBGL_STENCIL_INDEX8) ||
		(iWebGLRenderInstance->fattachment==WEBGL_DEPTH_STENCIL_ATTACHMENT && internalformat!=WEBGL_DEPTH_STENCIL) )
	{
		iWebGLInstanceID->fframeInvalidOp=WEBGL_FRAMEBUFFER_UNSUPPORTED;
	}
	else
	{
		iWebGLInstanceID->fframeInvalidOp=0;
		iWebGLRenderInstance->finternalFormat=internalformat;
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glRenderbufferStorage(target,internalformat,width,height);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	slim_handle_unlock(iWebGLInstanceID->fcurrentRenderBuffer);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "renderbufferStorage()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_sampleCoverage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_double value1;
    slim_bool invert;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_sampleCoverage);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method sampleCoverage()"));
    SLIM_DP(("DOM712_Method_sampleCoverage"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {float value,  boolean invert}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_sampleCoverage->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "sampleCoverage()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &value1,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    invert=TDOMArgs_ToBoolean(in_engine, in_argv, 1);

    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glSampleCoverage((slim_float) value1,(char) invert);	
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "sampleCoverage()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_scissor(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int x,y,width,height;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_scissor);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method scissor()"));
    SLIM_DP(("DOM712_Method_scissor"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {long x,  long y,  long width,  long height}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_scissor->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "scissor()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &x)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &y)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &width)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &height)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(width<0 || height<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);			
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glScissor(x,y,width,height);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "scissor()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_set(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int index;
    slim_double newValue;
    slim_bool finite;
    slim_int iftype,iftype2;
    slim_handle harray,harrayinfo,harrayinfo2;
    WebGLArrayInfo* arrayInfo,*arrayInfo2;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    TDOMBindClass *bind_class;
	TDOMObj element_obj;
	slim_int err;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_set);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method set()"));
    SLIM_DP(("DOM712_Method_set"));
#endif
#ifdef SLIM_CONFIG_USE_WEBGL

        /*
           Int8Array                 retval = void, args = {in char[] array, in optional unsigned long offset}, exceptions = {}
           Int8Array                 retval = void, args = {in char[] array, in optional unsigned long offset}, exceptions = {}
           Int8Array                 retval = void, args = {in char[] array, in optional unsigned long offset}, exceptions = {}
           Uint8Array                retval = void, args = {in unsigned char[] array, in optional unsigned long offset}, exceptions = {}
           Uint8Array                retval = void, args = {in unsigned char[] array, in optional unsigned long offset}, exceptions = {}
           Uint8Array                retval = void, args = {in unsigned char[] array, in optional unsigned long offset}, exceptions = {}
           Int16Array                retval = void, args = {in short[] array, in optional unsigned long offset}, exceptions = {}
           Int16Array                retval = void, args = {in short[] array, in optional unsigned long offset}, exceptions = {}
           Int16Array                retval = void, args = {in short[] array, in optional unsigned long offset}, exceptions = {}
           Uint16Array               retval = void, args = {in unsigned short[] array, in optional unsigned long offset}, exceptions = {}
           Uint16Array               retval = void, args = {in unsigned short[] array, in optional unsigned long offset}, exceptions = {}
           Uint16Array               retval = void, args = {in unsigned short[] array, in optional unsigned long offset}, exceptions = {}
           Int32Array                retval = void, args = {in long[] array, in optional unsigned long offset}, exceptions = {}
           Int32Array                retval = void, args = {in long[] array, in optional unsigned long offset}, exceptions = {}
           Int32Array                retval = void, args = {in long[] array, in optional unsigned long offset}, exceptions = {}
           Uint32Array               retval = void, args = {in unsigned long[] array, in optional unsigned long offset}, exceptions = {}
           Uint32Array               retval = void, args = {in unsigned long[] array, in optional unsigned long offset}, exceptions = {}
           Uint32Array               retval = void, args = {in unsigned long[] array, in optional unsigned long offset}, exceptions = {}
           Float32Array              retval = void, args = {in float[] array, in optional unsigned long offset}, exceptions = {}
           Float32Array              retval = void, args = {in float[] array, in optional unsigned long offset}, exceptions = {}
           Float32Array              retval = void, args = {in float[] array, in optional unsigned long offset}, exceptions = {}
           Float64Array              retval = void, args = {in double[] array, in optional unsigned long offset}, exceptions = {}
           Float64Array              retval = void, args = {in double[] array, in optional unsigned long offset}, exceptions = {}
           Float64Array              retval = void, args = {in double[] array, in optional unsigned long offset}, exceptions = {}
         */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_set->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "set()");
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	err = TDOMArgs_GetDOMObjAfterToString(in_argv, 0,2, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		slim_char* message;
		slim_int arrayLength=0;
		slim_bool isArray=slim_false;
		TDOMValue v;
		TDOMString name;

        bind_class = TScriptEngineClass_GetBindClass(engine_class);
        if (!DOMBind_IsInherit(bind_class, SLIM_DOM712_IF_ArrayBufferView, iftype)) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
        harrayinfo=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
        arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
		TDOMArgs_GetItemAfterToString(in_argv, 1,3, &v);
		if(jsFValue_GetCell(v))
		{	
			if(jsFValue_IsObject(v))
			{
				isArray=jsFValue_BelongsToArrayClass(v);
				if(!isArray)
				{
					TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
					slim_handle_unlock(harrayinfo);
					return;
				}
			}
		}
		if(isArray)
		{
			jsFCellArrayObject* arrayObj=sii_down_cast(jsFCellArrayObject *, TDOMValue_GetObj(&v));
			arrayLength=arrayObj->fLength;
			
		}
		

		
		if(isArray)
		{
			slim_handle harray;
			slim_double* array;
			slim_handle hNaNarray;
			slim_double* NaNarray;
			slim_int i=0;

			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                slim_handle_unlock(harrayinfo);
				return;
			}
			
			if(arrayLength+index>arrayInfo->fmaxCount || arrayLength>arrayInfo->fmaxCount || index>arrayInfo->fmaxCount)
			{
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				slim_handle_unlock(harrayinfo);
				return;
			}
			harray=slim_handle_alloc(sizeof(slim_double)*arrayLength);
			if(!harray){

				slim_handle_unlock(harrayinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			array=(slim_double*)slim_handle_lock(harray);
			hNaNarray=slim_handle_zeroalloc(sizeof(slim_double)*arrayLength);
			if(!hNaNarray){
				
				slim_handle_unlock(harrayinfo);
				slim_handle_unlock(harray);
				slim_handle_free(harray);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			NaNarray=(slim_double*)slim_handle_lock(hNaNarray);
			name=TDOMArgs_ToString(in_engine,in_argv,0);
			if (!name) {
				slim_handle_unlock(harrayinfo);
				slim_handle_unlock(harray);
				slim_handle_free(harray);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			message=TDOMString_Lock(name);
			String_ToFloat64Array(message,name->fLength,array,NaNarray,arrayLength);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			if (iftype==SLIM_DOM712_IF_Int8Array)
			{
                slim_tiny * in_array;
				in_array=(slim_tiny*)slim_handle_lock(arrayInfo->farray);
				in_array+=arrayInfo->fbyteOffset+index;
				for( i=0;i<arrayLength;i++)
				{
					in_array[i]=(slim_tiny)array[i];
				}
				slim_handle_unlock(arrayInfo->farray);
			}
			else if(iftype==SLIM_DOM712_IF_Uint8Array)
			{
                slim_byte * in_array;
				in_array=(slim_byte*)slim_handle_lock(arrayInfo->farray);
				in_array+=arrayInfo->fbyteOffset+index;
				for( i=0;i<arrayLength;i++)
				{
					in_array[i]=(slim_byte)array[i];
				}
				slim_handle_unlock(arrayInfo->farray);
			}
			else if(iftype==SLIM_DOM712_IF_Int16Array)
			{
                slim_short * in_array;
				in_array=(slim_short*)slim_handle_lock(arrayInfo->farray);
				in_array+=arrayInfo->fbyteOffset+(2*index);
				for( i=0;i<arrayLength;i++)
				{
					in_array[i]=(slim_short)array[i];
				}
				slim_handle_unlock(arrayInfo->farray);
			}
			else if(iftype==SLIM_DOM712_IF_Uint16Array)
			{
                slim_half * in_array;
				in_array=(slim_half*)slim_handle_lock(arrayInfo->farray);
				in_array+=arrayInfo->fbyteOffset+(2*index);
				for( i=0;i<arrayLength;i++)
				{
					in_array[i]=(slim_half)array[i];
				}
				slim_handle_unlock(arrayInfo->farray);
			}
			else if(iftype==SLIM_DOM712_IF_Int32Array)
			{
				slim_int * in_array;
				in_array=(slim_int*)slim_handle_lock(arrayInfo->farray);
				in_array+=arrayInfo->fbyteOffset+(4*index);
				for( i=0;i<arrayLength;i++)
				{
					in_array[i]=(slim_int)array[i];
				}
				slim_handle_unlock(arrayInfo->farray);
			}
			else if(iftype==SLIM_DOM712_IF_Uint32Array)
			{
				slim_word * in_array;
				in_array=(slim_word*)slim_handle_lock(arrayInfo->farray);
				in_array+=arrayInfo->fbyteOffset+(4*index);
				for( i=0;i<arrayLength;i++)
				{
					in_array[i]=(slim_word)array[i];
				}
				slim_handle_unlock(arrayInfo->farray);
			}
			else if(iftype==SLIM_DOM712_IF_Float32Array || iftype==SLIM_DOM712_IF_WebGLFloatArray)
			{
				slim_float * in_array;
				in_array=(slim_float*)slim_handle_lock(arrayInfo->farray);
				in_array+=arrayInfo->fbyteOffset+(4*index);
				for( i=0;i<arrayLength;i++)
				{
					in_array[i]=(slim_float)array[i];
				}
				slim_handle_unlock(arrayInfo->farray);
			}
			else if(iftype==SLIM_DOM712_IF_Float64Array)
			{
				slim_double * in_array;
				in_array=(slim_double*)slim_handle_lock(arrayInfo->farray);
				in_array+=arrayInfo->fbyteOffset+(8*index);
				for( i=0;i<arrayLength;i++)
				{
					in_array[i]=(slim_double)array[i];
				}
				slim_handle_unlock(arrayInfo->farray);
			}
			slim_handle_unlock(harray);
			slim_handle_free(harray);

			slim_handle_unlock(hNaNarray);
			slim_handle_free(NaNarray);

			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(harrayinfo);
			return;
		}
		
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			slim_handle_unlock(harrayinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
        if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &newValue, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			slim_handle_unlock(harrayinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
        if (!finite) {
                TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
                slim_handle_unlock(harrayinfo);
				return;
		}


        if (iftype==SLIM_DOM712_IF_Int8Array)
        {
                slim_tiny * array;
                harray=arrayInfo->farray;
                if(arrayInfo->fcount>index)
                {
                        array=(slim_tiny*)slim_handle_lock(harray);
                        array+=arrayInfo->fbyteOffset;
                        array[index]=(slim_tiny)newValue;
                        slim_handle_unlock(harray);
				}
		}
        else if(iftype==SLIM_DOM712_IF_Uint8Array)
        {
                slim_byte * array;
                harray=arrayInfo->farray;
                if(arrayInfo->fcount>index)
                {
                        array=(slim_byte*)slim_handle_lock(harray);
                        array+=arrayInfo->fbyteOffset;
                        array[index]=(slim_byte)newValue;
                        slim_handle_unlock(harray);
				}
		}
        else if(iftype==SLIM_DOM712_IF_Int16Array)
        {
                slim_short * array;
                harray=arrayInfo->farray;
                if(arrayInfo->fcount>index)
                {
                        array=(slim_short*)slim_handle_lock(harray);
                        array+=arrayInfo->fbyteOffset;
                        array[index]=(slim_short)newValue;
                        slim_handle_unlock(harray);
				}
		}
        else if(iftype==SLIM_DOM712_IF_Uint16Array)
        {
                slim_half * array;
                harray=arrayInfo->farray;
                if(arrayInfo->fcount>index)
                {
                        array=(slim_half*)slim_handle_lock(harray);
                        array+=arrayInfo->fbyteOffset;
                        array[index]=(slim_half)newValue;
                        slim_handle_unlock(harray);
				}
		}
        else if(iftype==SLIM_DOM712_IF_Int32Array)
        {
                slim_int * array;
                harray=arrayInfo->farray;
                if(arrayInfo->fcount>index)
                {
                        array=(slim_int*)slim_handle_lock(harray);
                        array+=arrayInfo->fbyteOffset;
                        array[index]=(slim_int)newValue;
                        slim_handle_unlock(harray);
				}
		}
        else if(iftype==SLIM_DOM712_IF_Uint32Array)
        {
                slim_word * array;
                harray=arrayInfo->farray;
                if(arrayInfo->fcount>index)
                {
                        array=(slim_word*)slim_handle_lock(harray);
                        array+=arrayInfo->fbyteOffset;
                        array[index]=(slim_word)newValue;
                        slim_handle_unlock(harray);
				}
		}
        else if(iftype==SLIM_DOM712_IF_Float32Array)
        {
                slim_float * array;
                harray=arrayInfo->farray;
                if(arrayInfo->fcount>index)
                {
                        array=(slim_float*)slim_handle_lock(harray);
                        array+=arrayInfo->fbyteOffset;
                        array[index]=(slim_float)newValue;
                        slim_handle_unlock(harray);
				}
		}
        else if(iftype==SLIM_DOM712_IF_Float64Array)
        {
                slim_double * array;
                harray=arrayInfo->farray;
                if(arrayInfo->fcount>index)
                {
                        array=(slim_double*)slim_handle_lock(harray);
                        array+=arrayInfo->fbyteOffset;
                        array[index]=(slim_double)newValue;
                        slim_handle_unlock(harray);
				}
		}
        slim_handle_unlock(harrayinfo);
        TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    iftype2 = TDOMObj_GetInterface(engine_class, element_obj);
	if(iftype2!=iftype)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	harrayinfo2=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	
    arrayInfo2=(WebGLArrayInfo*)slim_handle_lock(harrayinfo2);

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
			}

	if(arrayInfo2->fmaxCount < index || index<0)
	{
		slim_handle_unlock(harrayinfo2);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	else
	{
		slim_byte* array1,*array2;
		slim_int cellSize=arrayInfo2->fcellSize;
		harrayinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
		
		arrayInfo=(WebGLArrayInfo*)slim_handle_lock(harrayinfo);
		array1=(slim_byte*)slim_handle_lock(arrayInfo->farray);
		array2=(slim_byte*)slim_handle_lock(arrayInfo2->farray);
		array1+=arrayInfo->fbyteOffset;

		if(index+arrayInfo->fcount >arrayInfo2->fcount || arrayInfo->fcount >arrayInfo2->fcount)
		{
			slim_handle_unlock(harrayinfo);
			slim_handle_unlock(harrayinfo2);
			slim_handle_unlock(arrayInfo->farray);
			slim_handle_unlock(arrayInfo2->farray);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}
		array2+=arrayInfo2->fbyteOffset+index*cellSize;
		slim_memcpy(array2,array1,arrayInfo->fcount*cellSize);


		slim_handle_unlock(harrayinfo);
		slim_handle_unlock(harrayinfo2);
		slim_handle_unlock(arrayInfo->farray);
		slim_handle_unlock(arrayInfo2->farray);
	}

     TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "set()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_setFloat32(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* tmpVal;
	slim_float* tmpValf;
	slim_double inValue;
	slim_float inValuef;
	slim_bool littleEndian=slim_true;
	slim_bool finite;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_setFloat32);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setFloat32()"));
    SLIM_DP(("DOM712_Method_setFloat32"));
#endif
    /*
       DataView                  retval = void, args = {in unsigned long byteOffset, in float value, in optional boolean littleEndian}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_setFloat32->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setFloat32()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &inValue,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==3)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	inValuef=(slim_float)inValue;
	if(!littleEndian)
	{
		slim_float tmp2=inValuef;
		slim_byte *tmp=(slim_byte*)&tmp2;
		tmpVal=(slim_byte*)&inValuef;
		tmpVal[0]=tmp[3];
		tmpVal[1]=tmp[2];
		tmpVal[2]=tmp[1];
		tmpVal[3]=tmp[0];
	}
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-3>index)
		{
			tmpVal=slim_handle_lock(arraybufferinfo->farray);
			tmpVal+=arraybufferinfo->fbyteLength+index;
			tmpValf=(slim_float*)tmpVal;
			tmpValf[0]=inValuef;
			slim_handle_unlock(arraybufferinfo->farray);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setFloat32()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_setFloat64(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* tmpVal;
	slim_double* tmpValf;
	slim_double inValue;
	slim_double inValuef;
	slim_bool littleEndian=slim_true;
	slim_bool finite;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_setFloat64);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setFloat64()"));
    SLIM_DP(("DOM712_Method_setFloat64"));
#endif
    /*
       DataView                  retval = void, args = {in unsigned long byteOffset, in double value, in  optional boolean littleEndian}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_setFloat64->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setFloat64()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &inValue,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==3)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	inValuef=(slim_double)inValue;
	if(!littleEndian)
	{
		slim_double tmp2=inValuef;
		slim_byte *tmp=(slim_byte*)&tmp2;
		tmpVal=(slim_byte*)&inValuef;
		tmpVal[0]=tmp[7];
		tmpVal[1]=tmp[6];
		tmpVal[2]=tmp[5];
		tmpVal[3]=tmp[4];
		tmpVal[4]=tmp[3];
		tmpVal[5]=tmp[2];
		tmpVal[6]=tmp[1];
		tmpVal[7]=tmp[0];
	}
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-7>index)
		{
			tmpVal=slim_handle_lock(arraybufferinfo->farray);
			tmpVal+=arraybufferinfo->fbyteLength+index;
			tmpValf=(slim_double*)tmpVal;
			tmpValf[0]=inValuef;
			slim_handle_unlock(arraybufferinfo->farray);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setFloat64()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_setInt16(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* tmpVal;
	slim_short* tmpValf;
	slim_double inValue;
	slim_short inValuef;
	slim_bool littleEndian=slim_true;
	slim_bool finite;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_setInt16);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setInt16()"));
    SLIM_DP(("DOM712_Method_setInt16"));
#endif
        /*
           DataView                  retval = void, args = {in unsigned long byteOffset, in short value, in optional boolean littleEndian}, exceptions = {}
         */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_setInt16->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setInt16()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &inValue,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==3)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	inValuef=(slim_short)inValue;
	if(!littleEndian)
	{
		slim_short tmp2=inValuef;
		slim_byte *tmp=(slim_byte*)&tmp2;
		tmpVal=(slim_byte*)&inValuef;
		tmpVal[0]=tmp[1];
		tmpVal[1]=tmp[0];
	}
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-3>index)
		{
			tmpVal=slim_handle_lock(arraybufferinfo->farray);
			tmpVal+=arraybufferinfo->fbyteLength+index;
			tmpValf=(slim_short*)tmpVal;
			tmpValf[0]=inValuef;
			slim_handle_unlock(arraybufferinfo->farray);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setInt16()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_setInt32(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* tmpVal;
	slim_int* tmpValf;
	slim_double inValue;
	slim_int inValuef;
	slim_bool littleEndian=slim_true;
	slim_bool finite;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_setInt32);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setInt32()"));
    SLIM_DP(("DOM712_Method_setInt32"));
#endif
    /*
       DataView                  retval = void, args = {in unsigned long byteOffset, in long value, in optional boolean littleEndian}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_setInt32->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setInt32()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &inValue,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==3)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	inValuef=(slim_int)inValue;
	if(!littleEndian)
	{
		slim_int tmp2=inValuef;
		slim_byte *tmp=(slim_byte*)&tmp2;
		tmpVal=(slim_byte*)&inValuef;
		tmpVal[0]=tmp[3];
		tmpVal[1]=tmp[2];
		tmpVal[2]=tmp[1];
		tmpVal[3]=tmp[0];
	}
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-3>index)
		{
			tmpVal=slim_handle_lock(arraybufferinfo->farray);
			tmpVal+=arraybufferinfo->fbyteLength+index;
			tmpValf=(slim_int*)tmpVal;
			tmpValf[0]=inValuef;
			slim_handle_unlock(arraybufferinfo->farray);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setInt32()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_setInt8(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_tiny* tmpVal;
	slim_int inValue;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_setInt8);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setInt8()"));
    SLIM_DP(("DOM712_Method_setInt8"));
#endif
        /*
           DataView                  retval = void, args = {in unsigned long byteOffset, in char value}, exceptions = {}
         */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_setInt8->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setInt8()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &inValue)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset>index)
		{
			tmpVal=slim_handle_lock(arraybufferinfo->farray);
			tmpVal+=arraybufferinfo->fbyteLength+index;
			tmpVal[0]=inValue;
			slim_handle_unlock(arraybufferinfo->farray);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setInt8()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_setUint16(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* tmpVal;
	slim_half* tmpValf;
	slim_double inValue;
	slim_half inValuef;
	slim_bool littleEndian=slim_true;
	slim_bool finite;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_setUint16);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setUint16()"));
    SLIM_DP(("DOM712_Method_setUint16"));
#endif
    /*
       DataView                  retval = void, args = {in unsigned long byteOffset, in unsigned short value, in optional boolean littleEndian}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_setUint16->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setUint16()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &inValue,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==3)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	inValuef=(slim_half)inValue;
	if(!littleEndian)
	{
		slim_half tmp2=inValuef;
		slim_byte *tmp=(slim_byte*)&tmp2;
		tmpVal=(slim_byte*)&inValuef;
		tmpVal[0]=tmp[1];
		tmpVal[1]=tmp[0];
	}
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-3>index)
		{
			tmpVal=slim_handle_lock(arraybufferinfo->farray);
			tmpVal+=arraybufferinfo->fbyteLength+index;
			tmpValf=(slim_half*)tmpVal;
			tmpValf[0]=inValuef;
			slim_handle_unlock(arraybufferinfo->farray);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setUint16()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_setUint32(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* tmpVal;
	slim_word* tmpValf;
	slim_double inValue;
	slim_word inValuef;
	slim_bool littleEndian=slim_true;
	slim_bool finite;
#endif
#ifdef SLIM_CONFIG_USE_DEBUG
    SLIM_ENTER(DOM712_Method_setUint32);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setUint32()"));
    SLIM_DP(("DOM712_Method_setUint32"));
#endif
    /*
       DataView                  retval = void, args = {in unsigned long byteOffset, in unsigned long value, in optional boolean littleEndian}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_setUint32->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setUint32()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &inValue,&finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==3)
		littleEndian=TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	inValuef=(slim_word)inValue;
	if(!littleEndian)
	{
		slim_word tmp2=inValuef;
		slim_byte *tmp=(slim_byte*)&tmp2;
		tmpVal=(slim_byte*)&inValuef;
		tmpVal[0]=tmp[3];
		tmpVal[1]=tmp[2];
		tmpVal[2]=tmp[1];
		tmpVal[3]=tmp[0];
	}
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset-3>index)
		{
			tmpVal=slim_handle_lock(arraybufferinfo->farray);
			tmpVal+=arraybufferinfo->fbyteLength+index;
			tmpValf=(slim_word*)tmpVal;
			tmpValf[0]=inValuef;
			slim_handle_unlock(arraybufferinfo->farray);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setUint32()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_setUint8(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int index;
	slim_handle harraybufferinfo;
	WebGLArrayInfo*arraybufferinfo;
	slim_byte* tmpVal;
	slim_int inValue;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_setUint8);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setUint8()"));
    SLIM_DP(("DOM712_Method_setUint8"));
#endif
    /*
       DataView                  retval = void, args = {in unsigned long byteOffset, in unsigned char value}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_setUint8->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setUint8()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &inValue)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(index>=0)
	{
		harraybufferinfo=TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
		if(arraybufferinfo->fbyteLength-arraybufferinfo->fbyteOffset>index)
		{
			tmpVal=slim_handle_lock(arraybufferinfo->farray);
			tmpVal+=arraybufferinfo->fbyteLength+index;
			tmpVal[0]=inValue;
			slim_handle_unlock(arraybufferinfo->farray);
		}
		slim_handle_unlock(harraybufferinfo);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setUint8()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


void
DOM712_Method_shaderSource(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int shader;
    TDOMString source;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int err;
	slim_handle parent,hshader;
#endif /* SLIM_CONFIG_USE_WEBGL */
    SLIM_ENTER(DOM712_Method_shaderSource);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method shaderSource()"));
    SLIM_DP(("DOM712_Method_shaderSource"));
    /*
       WebGLRenderingContext     retval = void, args = { WebGLShader shader,  DOMString source}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_shaderSource->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "shaderSource()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get shader value: */
	source=TDOMArgs_ToString(in_engine,in_argv,1);
	if (!source) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
		}
	hWebGLInstanceID = TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetShaderValue(in_engine,0,2,in_argv,&shader,&hshader,&parent,slim_nil);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_NOTSUPPORTED)
	{

		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	else if (err==SLIM_E_OK)
	{
		/*Get source: */
		TWEBGLShader* ishader;
		
		if(hWebGLInstanceID!=parent)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			TDOMString_Delete(source);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		ishader=slim_handle_lock(hshader);
		slim_handle_unlock(hshader);
		{
			slim_char* str=TDOMString_Lock(source);
			slim_char* str2,*temp_var;
			slim_int i;
			slim_bool more_than_one=slim_false,rem=slim_false,comment_line=slim_false,comment_box=slim_false,is_struct=slim_false,is_vector=slim_false,is_uniform=slim_false;
			slim_int var_len=0;
			if(source->fLength>0)
			{
				
				slim_int len=source->fLength;
				for(i=0;i<len;i++)
				{
					if(str[i]=='/'&& str[i+1]=='/')
						comment_line=slim_true;
					if(str[i]==10 &&comment_line)
						comment_line=slim_false;

					if(str[i]=='/'&& str[i+1]=='*')
						comment_box=slim_true;
					if(str[i]=='*'&& str[i+1]=='/'&&comment_box)
						comment_box=slim_false;
					
					if((str[i]=='\"' || str[i]=='$' || str[i]=='@' || str[i]=='\\' || str[i]=='\'' || str[i]=='`') && !comment_line && !comment_box) 
					{
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
						slim_handle_unlock(hWebGLInstanceID);
						TDOMString_Unlock(source);
						TDOMString_Delete(source);
						TScriptEngine_SetReturn_void(in_engine);
						if(rem)
							slim_memory_free(str);
							return;
					}
					if(i<len-5)
					{
						//cannot be structure field _webgl && webgl_
						if(str[i]=='s' && str[i+1]=='t' && str[i+2]=='r' && str[i+3]=='u' && str[i+4]=='c' && str[i+5]=='t')
							is_struct=slim_true;
						if(str[i]=='}'&&is_struct)
							is_struct=slim_false;

						//is this a vector name
						if(str[i]=='v' && str[i+1]=='e' && str[i+2]=='c')
							is_vector=slim_true;
						if(str[i]==';'&& is_vector)
							is_vector=slim_false;

						/*checking for uniform*/
						if(!comment_box&&!comment_line){
							if(str[i]=='u' && str[i+1]=='n' && str[i+2]=='i' && str[i+3]=='f' && str[i+4]=='o' && str[i+5]=='r'){
								slim_int k=i+5;
								slim_int x=i+5;
								slim_int break_beetween_variables=i+5;/*for extra loop*/
								slim_bool ext;
								slim_int z=0;
								is_uniform=slim_true;
								
							/*copy the variable name*/
							for(k;k<len;k++){
									var_len=0;
									ext=slim_false;
									z=0;
									if(str[k]==';'||more_than_one){/*search till';'*/
										/*just in case we have more than one uniform variable*/								
											
												while(1){/*counting the variable length*/
													var_len++;/*variable length*/
													k--;
													if(str[k]==' '||str[k]==','){
														break_beetween_variables=k;
														break;
													}
													
												
												}
												if(str[k]==' ')/*just one variable or last*/
													more_than_one=slim_false;
																							
												
												if(str[k]==',')/*More than one variable*/
													more_than_one=slim_true;

												temp_var=slim_memory_alloc(var_len);
												//z=0;
												while(1){
													
													temp_var[z]=str[k+1];/*copying without ';'and ' '/','*/
													k++;
													z++;
													if(str[k+1]==';'||str[k+1]==','){

														temp_var[z]=0;
														break;
														
													}
												}

										for(x;x<len;x++){/*scan whole shader from the moment when we found uniform variable*/
											if(str[x]=='/'&& str[x+1]=='/')
												comment_line=slim_true;
											if(str[x]==10 &&comment_line)
												comment_line=slim_false;
											
											if(str[x]=='/'&& str[x+1]=='*')
												comment_box=slim_true;
											if(str[x]=='*'&& str[x+1]=='/'&&comment_box)
												comment_box=slim_false;
											if(!comment_box&&!comment_line){
												if((str[x-1]==' '&& str[x]=='f' && str[x+1]=='o' && str[x+2]=='r')||(str[x]=='w' && str[x+1]=='h' && str[x+2]=='i'&& str[x+3]=='l'&& str[x+4]=='e')){
														slim_int s;
														for(s=x;s<len;s++){/*we found for/while looking for the end of loop*/
															
															if(str[s]==')'){/*end of for but no variable found*/
																k=break_beetween_variables-1;
																//x=i+4;
																ext=slim_true;
																break;
															}
															
															
															if(slim_strncmp(str+s,temp_var,var_len-1)==0){ /*if 0 than strings matches -we found variable in loop-return error*/
																webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
																slim_handle_unlock(hWebGLInstanceID);
																TDOMString_Unlock(source);
																TDOMString_Delete(source);
																slim_memory_free(temp_var);
																TScriptEngine_SetReturn_void(in_engine);
																return;
															}
																	
														}
														if(s>=len)
															break;
												}
											}
											if(ext==slim_true)
												break;
											
										
										}
										slim_memory_free(temp_var);
										if(x>=len)
											break;
										
									}
									if(ext==slim_true&&more_than_one==slim_false)
										break;
									
								}
								
							}
						}

						if(str[i]=='h' && str[i+1]=='i' && str[i+2]=='g' && str[i+3]=='h' && str[i+4]=='p')
						{
							if(str[i-1]==' ' && str[i+5]==' ')
							{
								str2=(slim_char*)slim_memory_alloc(len+4);
								if(!str2){
									TScriptEngine_SetMemoryError(in_engine);
									slim_handle_unlock(hWebGLInstanceID);
									TDOMString_Unlock(source);
									TDOMString_Delete(source);
									return;
								}
								slim_memcpy(str2,str,i);
								str2[i]='m';
								str2[i+1]='e';
								str2[i+2]='d';
								str2[i+3]='i';
								str2[i+4]='u';
								str2[i+5]='m';
								str2[i+6]='p';
								slim_memcpy(str2+i+6,str+i+4,len-i-3);
								if(rem)
								{
									slim_memory_free(str);
								}
								else
								{
									rem=slim_true;
								}
								str=str2;
								len+=2;
							}
						}
						//ugh need to check if extensions are enabled  (in FF it's always returning error)
						if(str[i]=='d' && str[i+1]=='F' && str[i+2]=='d'&& str[i+3]=='x')
						{									
							webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
							slim_handle_unlock(hWebGLInstanceID);
							TDOMString_Unlock(source);
							TDOMString_Delete(source);
							TScriptEngine_SetReturn_void(in_engine);
							if(rem)
								slim_memory_free(str);
							return;
						}

						if(str[i]=='_' && str[i+1]=='w' && str[i+2]=='e' && str[i+3]=='b' && str[i+4]=='g' && str[i+5]=='l')
						{
							///this is function,struct,vector
							if(i>0 &&(str[i-1]==' '||str[i-1]=='	')){
								if(!comment_box&&!comment_line)
								{
									slim_int k=i+5;
									while (str[k]!=';'){
										if (str[k]=='('|| is_struct||is_vector){
#ifdef SLIM_CONFIG_DEBUG
											SLIM_DP(("_WEBGL NOT ALLOWED"));
#endif
											webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
											slim_handle_unlock(hWebGLInstanceID);
											TDOMString_Unlock(source);
											TDOMString_Delete(source);
											TScriptEngine_SetReturn_void(in_engine);
											if(rem)
												slim_memory_free(str);
											return;
										}
									}
								}
							}
					
						}
						if(str[i]=='w' && str[i+1]=='e' && str[i+2]=='b' && str[i+3]=='g' && str[i+4]=='l' && str[i+5]=='_')
						{
							///this is function,struct,vector
							slim_int k=i+5;
							if(str[i-1]==' '){
								if(!comment_box&&!comment_line)
								{					
								
									while (str[k]!=';'){
										
										if (str[k]=='('|| is_struct||is_vector){
#ifdef SLIM_CONFIG_DEBUG
											SLIM_DP(("WEBGL_  NOT ALLOWED"));
#endif
											webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
											slim_handle_unlock(hWebGLInstanceID);
											TDOMString_Unlock(source);
											TDOMString_Delete(source);
											TScriptEngine_SetReturn_void(in_engine);
											if(rem)
												slim_memory_free(str);
											return;
										}
										
										k++;
									}
								//	if(is_struct)
								}
							}
						}
					}
				}
			}
			if(comment_box)
			{
#ifdef SLIM_CONFIG_DEBUG
				SLIM_DP(("COMENNT WITHOUT END NOT ALLOWED"));
#endif
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
				slim_handle_unlock(hWebGLInstanceID);
				TDOMString_Unlock(source);
				TDOMString_Delete(source);
				TScriptEngine_SetReturn_void(in_engine);
				if(rem)
					slim_memory_free(str);
				return;
			}
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glShaderSource(shader,1,(GLchar**)(&str),NULL);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			SLIM_DP(("SHADER: %s", source));
			checkError();
#endif
			if(rem)
				slim_memory_free(str);
		}
		
		slim_handle_unlock(hWebGLInstanceID);
		TDOMString_Unlock(source);
		TDOMString_Delete(source);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
        /* Ugh!: N/A */
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "shaderSource()");
        TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_stencilFunc(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int func,ref1,mask;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_stencilFunc);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stencilFunc()"));
    SLIM_DP(("DOM712_Method_stencilFunc"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = { unsigned long func,  long ref,  unsigned long mask}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_stencilFunc->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stencilFunc()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &func)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &ref1)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &mask)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glStencilFunc(func,ref1,mask);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "stencilFunc()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_stencilFuncSeparate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int face,func,ref1,mask;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_stencilFuncSeparate);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stencilFuncSeparate()"));
    SLIM_DP(("DOM712_Method_stencilFuncSeparate"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = { unsigned long face,  unsigned long func,  long ref,  unsigned long mask}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_stencilFuncSeparate->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stencilFuncSeparate()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &face)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &func)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &ref1)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &mask)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glStencilFuncSeparate(face,func,ref1,mask);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "stencilFuncSeparate()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_stencilMask(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int mask;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_stencilMask);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stencilMask()"));
    SLIM_DP(("DOM712_Method_stencilMask"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = { unsigned long mask}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_stencilMask->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stencilMask()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &mask)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glStencilMask(mask);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "stencilMask()");
	TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_stencilMaskSeparate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int face,mask;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_stencilMaskSeparate);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stencilMaskSeparate()"));
    SLIM_DP(("DOM712_Method_stencilMaskSeparate"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = { unsigned long face,  unsigned long mask}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_stencilMaskSeparate->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stencilMaskSeparate()");
	}


#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &face)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &mask)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glStencilMaskSeparate(face,mask);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "stencilMaskSeparate()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_stencilOp(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int fail,zfail,zpass;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_stencilOp);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stencilOp()"));
    SLIM_DP(("DOM712_Method_stencilOp"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {unsigned long fail,  unsigned long zfail,  unsigned long zpass}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_stencilOp->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stencilOp()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &fail)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &zfail)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &zpass)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glStencilOp(fail,zfail,zpass);
		
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif

	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "stencilOp()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_stencilOpSeparate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int face,fail,zfail,zpass;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_stencilOpSeparate);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stencilOpSeparate()"));
    SLIM_DP(("DOM712_Method_stencilOpSeparate"));
#endif
	/*
       WebGLRenderingContext     retval = void, args = {unsigned long face, unsigned long fail, unsigned long zfail,  unsigned long zpass}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_stencilOpSeparate->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stencilOpSeparate()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &face)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &fail)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &zfail)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &zpass)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glStencilOpSeparate(face,fail,zfail,zpass);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "stencilOpSeparate()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_subarray(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
    TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);
    slim_int iftype = TDOMObj_GetInterface(engine_class, in_obj);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_subarray);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method subarray()"));
    SLIM_DP(("DOM712_Method_subarray"));
#endif
    /*
       Int8Array                 retval = IntArray, args = {in long start, in long end}, exceptions = {}
       Uint8Array                retval = UintArray, args = {in long start, in long end}, exceptions = {}
       Int16Array                retval = IntArray, args = {in long start, in long end}, exceptions = {}
       Uint16Array               retval = UintArray, args = {in long start, in long end}, exceptions = {}
       Int32Array                retval = IntArray, args = {in long start, in long end}, exceptions = {}
       Uint32Array               retval = UintArray, args = {in long start, in long end}, exceptions = {}
       Float32Array              retval = FloatArray, args = {in long start, in long end}, exceptions = {}
       Float64Array              retval = FloatArray, args = {in long start, in long end}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_subarray->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "subarray()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    if (DOMBind_IsInherit(bind_class, SLIM_DOM712_IF_ArrayBufferView, iftype))
	{
		slim_int cellSize;
		TDOMObj out_obj;
		slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
		WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
		slim_int begin,end;
		slim_handle harraybufferinfo=TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
		WebGLArrayInfo*arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);

		if(!hinfo){
			TScriptEngine_SetMemoryError(in_engine);
			slim_handle_unlock(hinfo);
			slim_handle_unlock(harraybufferinfo);
			return;
		}
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &begin)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			begin=0;
		}

		if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &end)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			end=arraybufferinfo->fmaxCount;
		}

		if(TDOMArgs_Length(in_argv)==1)
		{
			end=arraybufferinfo->fmaxCount;
		}
		else if(begin>=arraybufferinfo->fcount)
		{
			begin=0;
			end=0;
		}
		else if(end<0)
		{
			end=arraybufferinfo->fmaxCount-end;
			if(end<begin)
				end=begin;
		}
        else if(end >arraybufferinfo->fmaxCount)
		{
				end=arraybufferinfo->fmaxCount;
		}
		else if(end<begin)
		{
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			slim_handle_unlock(harraybufferinfo);
			slim_handle_unlock(hinfo);
			return;
		}
		if(begin<0)
		{
			begin=arraybufferinfo->fmaxCount+begin;
			if(begin<0)
			begin=0;
		}
		
		cellSize=arraybufferinfo->fcellSize;
		
		info->fBufferUseCnt=slim_false;
		info->farray=arraybufferinfo->farray;
		info->fNaNarray=arraybufferinfo->fNaNarray;
        info->fcount=end-begin;
        info->fmaxCount=end-begin;
        info->fbyteOffset=arraybufferinfo->fbyteOffset+begin*cellSize;
        info->fbyteLength=info->fcount*cellSize;
        slim_handle_unlock(harraybufferinfo);
		{
			TDOMBindClass *bind_class;
			slim_pix window_pix;
			bind_class = TScriptEngineClass_GetBindClass(engine_class);
			window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
			out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,iftype);
			if (TDOMObj_IsNil(out_obj))
			{
				slim_handle_unlock(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			TDOMObj_SetWebGLObjectValue(engine_class,out_obj,hinfo);
			TScriptEngine_SetReturn_obj(in_engine,out_obj);
		}
        slim_handle_unlock(hinfo);
	}
	else
	{
        TScriptEngine_SetReturn_void(in_engine);
	}
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "subarray()");
	TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_WEBGL */
}

static void prepareTexImagePixels(TWEBGLinstanceID* in_iWebGLInstanceID,slim_int in_width,slim_int in_height,slim_opaque inout_pixels,slim_int in_cellSize,slim_bool in_isNotFromArrayBuffer,slim_int in_format)
{
	slim_int  downline,  x, y,i;
	slim_byte tmppixel[4];
	slim_byte* out_pixs= (slim_byte*)inout_pixels;
	slim_int downWidhtPointer,upLineWdthPtr;
	slim_byte tmppixel2;
	slim_int alphaPos=0;
	slim_bool ab=!in_isNotFromArrayBuffer;

	if(in_format==WEBGL_RGBA)
		alphaPos=3;
	else if(in_format==WEBGL_LUMINANCE_ALPHA)
		alphaPos=1;
	for (y=0; y<in_height/2; y++)
				{
		downline = in_height-y-1;
		for (x=0; x<in_width; x++)
		{
			downWidhtPointer=downline*in_width*in_cellSize+x*in_cellSize;
			upLineWdthPtr=y*in_width*in_cellSize+x*in_cellSize;
			if(in_isNotFromArrayBuffer)
			{
				/*Browser image pixel format to RGBA*/
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
				out_pixs[downWidhtPointer+3]=0xFF-out_pixs[downWidhtPointer+3];
				out_pixs[upLineWdthPtr+3]=0xFF-out_pixs[upLineWdthPtr+3];
#endif
				/*swap blue & red*/
				//Zamiana kolorów w pikselu na dole
				tmppixel2=out_pixs[downWidhtPointer];
				out_pixs[downWidhtPointer]=out_pixs[downWidhtPointer+2];
				out_pixs[downWidhtPointer+2]=tmppixel2;

				//Zamiana kolorów w pikselu na górze
				tmppixel2=out_pixs[upLineWdthPtr];
				out_pixs[upLineWdthPtr]=out_pixs[upLineWdthPtr+2];
				out_pixs[upLineWdthPtr+2]=tmppixel2;
			}
			if(in_iWebGLInstanceID->fpixelStoreiUPAW && alphaPos)
			{
				slim_double alphaMult=(slim_double) out_pixs[downWidhtPointer+alphaPos];
				slim_double uPalphaMult=(slim_double) out_pixs[upLineWdthPtr+alphaPos];
				alphaMult/=255;
				uPalphaMult/=255;
				for(i=0;i<in_cellSize-1;i++)
				{
					out_pixs[downWidhtPointer+i]=(slim_byte) (alphaMult*out_pixs[downWidhtPointer+i]);
					out_pixs[upLineWdthPtr+i]=(slim_byte) (uPalphaMult*out_pixs[upLineWdthPtr+i]);
				}
			}

			//Zamian pikseli góra/dó³
			if(in_iWebGLInstanceID->fpixelStoreiUFYW)
			{
				for(i=0;i<in_cellSize;i++)
				{
					tmppixel[i] = out_pixs[upLineWdthPtr+i];
					out_pixs[upLineWdthPtr+i] = out_pixs[downWidhtPointer+i];
					out_pixs[downWidhtPointer+i]=tmppixel[i];
				}
			}
		}
	}
	if(in_height%2)
	{
		if( in_isNotFromArrayBuffer)
		{
			downline=in_height/2;
			for (x=0; x<in_width; x++)
			{
				downWidhtPointer=downline*in_width*in_cellSize+x*in_cellSize;
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
				out_pixs[downWidhtPointer+3]=0xFF-out_pixs[downWidhtPointer+3];
#endif
				/*swap blue & red*/
				tmppixel2=out_pixs[downWidhtPointer];
				out_pixs[downWidhtPointer]  =out_pixs[downWidhtPointer+2];
				out_pixs[downWidhtPointer+2]=tmppixel2;
			}
		}
		if(in_iWebGLInstanceID->fpixelStoreiUPAW && alphaPos)
		{
			slim_double alphaMult;
			downline=in_height/2;
			for (x=0; x<in_width; x++)
			{
				downWidhtPointer=downline*in_width*in_cellSize+x*in_cellSize;
				alphaMult=(slim_double) out_pixs[downWidhtPointer+alphaPos];
				alphaMult/=255;
				for(i=0;i<in_cellSize-1;i++)
				{
					out_pixs[downWidhtPointer+i]=(slim_byte) (alphaMult*out_pixs[downWidhtPointer+i]);
				}
			}
		}
	}
}
static void prepareTexImagePixelsRGBA_4_4_4_4(slim_int in_width,slim_int in_height,slim_opaque inout_pixels)
{
	slim_int x, y;
	slim_byte* out_pixs= (slim_byte*)inout_pixels;
	slim_half *pixelPointer=(slim_half*)inout_pixels;
	slim_half tmpPixel;
	slim_double tmpVal;
	slim_double tmp=15.0/255.0;

	for (y=0; y<in_height; y++)
	{
		for (x=0; x<in_width; x++)
		{
			tmpVal=out_pixs[0]*tmp;
			tmpPixel=(slim_half)tmpVal;
			tmpPixel<<=4;

			tmpVal=out_pixs[1]*tmp;
			tmpPixel|=(slim_half)(tmpVal);
			tmpPixel<<=4;

			tmpVal=out_pixs[2]*tmp;
			tmpPixel|=(slim_half)(tmpVal);
			tmpPixel<<=4;

			tmpVal=out_pixs[3]*tmp;
			tmpPixel|=(slim_half)(tmpVal);
			pixelPointer[0]=tmpPixel;
			pixelPointer+=1;
			out_pixs+=4;
		}
	}
}
static void prepareTexImagePixelsRGBA_5_5_5_1(slim_int in_width,slim_int in_height,slim_opaque inout_pixels)
{
	slim_int  x, y;
	slim_byte* out_pixs= (slim_byte*)inout_pixels;
	slim_half *pixelPointer=(slim_half*)inout_pixels;
	slim_half tmpPixel;
	slim_double tmpVal;
	slim_double tmp=31.0/255.0;

	for (y=0; y<in_height; y++)
	{
		for (x=0; x<in_width; x++)
		{
			tmpVal=out_pixs[0]*tmp;
			tmpPixel=(slim_half)tmpVal;
			tmpPixel<<=5;

			tmpVal=out_pixs[1]*tmp;
			tmpPixel|=(slim_half)(tmpVal);
			tmpPixel<<=5;

			tmpVal=out_pixs[2]*tmp;
			tmpPixel|=(slim_half)tmpVal;
			tmpPixel<<=1;

			if(out_pixs[3]>127)
			tmpPixel|=0x1;	

			pixelPointer[0]=tmpPixel;
			pixelPointer+=1;
			out_pixs+=4;
		}
	}
}

static void prepareTexImagePixelsRGBA_5_6_5(slim_int in_width,slim_int in_height,slim_opaque inout_pixels)
{
	slim_int  x, y;
	slim_byte* out_pixs= (slim_byte*)inout_pixels;
	slim_half *pixelPointer=(slim_half*)inout_pixels;
	slim_half tmpPixel;
	slim_double tmpVal;
	slim_double tmp=63.0/255.0;
	slim_double tmp2=31.0/255.0;
	for (y=0; y<in_height; y++)
	{
		for (x=0; x<in_width; x++)
		{
			tmpVal=out_pixs[0]*tmp2;
			tmpPixel=(slim_half)tmpVal;
			tmpPixel<<=6;
			
			tmpVal=out_pixs[1]*tmp;
			tmpPixel|=(slim_half)(tmpVal);
			tmpPixel<<=5;
			
			tmpVal=out_pixs[2]*tmp2;
			tmpPixel|=(slim_half)tmpVal;

			
			pixelPointer[0]=tmpPixel;
			pixelPointer+=1;
			out_pixs+=4;
		}
	}
}
static void prepareTexImagePixelsRGBA_RGB(slim_int in_width,slim_int in_height,slim_opaque inout_pixels)
{
	slim_int  x, y;
	slim_byte* out_pixs= (slim_byte*)inout_pixels;

	for (y=0; y<in_height; y++)
	{
		for (x=0; x<in_width; x++)
		{
			out_pixs[3]=255;
			out_pixs+=4;
		}
	}
}

static void prepareTexImagePixelsRGBA(TWEBGLinstanceID* in_iWebGLInstanceID,slim_int in_width,slim_int in_height,slim_opaque inout_pixels,slim_int in_cellSize,slim_bool in_isNotFromArrayBuffer,slim_int in_format,slim_int type)
{
	slim_int  downline,  x, y,i;
	slim_byte tmppixel[4];
	slim_byte* out_pixs= (slim_byte*)inout_pixels;
	slim_int downWidhtPointer,upLineWdthPtr;
	slim_byte tmppixel2;
	slim_int alphaPos=0;
	slim_bool ab=!in_isNotFromArrayBuffer;
	
	if(in_format==WEBGL_RGBA)
		alphaPos=3;
	else if(in_format==WEBGL_LUMINANCE_ALPHA)
		alphaPos=1;
	for (y=0; y<in_height/2; y++)
				{
		downline = in_height-y-1;
		for (x=0; x<in_width; x++)
		{
			downWidhtPointer=downline*in_width*in_cellSize+x*in_cellSize;
			upLineWdthPtr=y*in_width*in_cellSize+x*in_cellSize;
			if(in_isNotFromArrayBuffer)
			{
				/*Browser image pixel format to RGBA*/
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
				out_pixs[downWidhtPointer+3]=0xFF-out_pixs[downWidhtPointer+3];
				out_pixs[upLineWdthPtr+3]=0xFF-out_pixs[upLineWdthPtr+3];
#endif
				/*swap blue & red*/
				//Zamiana kolorów w pikselu na dole
				tmppixel2=out_pixs[downWidhtPointer];
				out_pixs[downWidhtPointer]=out_pixs[downWidhtPointer+2];
				out_pixs[downWidhtPointer+2]=tmppixel2;
				
				//Zamiana kolorów w pikselu na górze
				tmppixel2=out_pixs[upLineWdthPtr];
				out_pixs[upLineWdthPtr]=out_pixs[upLineWdthPtr+2];
				out_pixs[upLineWdthPtr+2]=tmppixel2;
			}
			if(in_iWebGLInstanceID->fpixelStoreiUPAW && alphaPos)
			{
				slim_double alphaMult=(slim_double) out_pixs[downWidhtPointer+alphaPos];
				slim_double uPalphaMult=(slim_double) out_pixs[upLineWdthPtr+alphaPos];
				alphaMult/=255;
				uPalphaMult/=255;
				for(i=0;i<in_cellSize-1;i++)
				{
					out_pixs[downWidhtPointer+i]=(slim_byte) (alphaMult*out_pixs[downWidhtPointer+i]);
					out_pixs[upLineWdthPtr+i]=(slim_byte) (uPalphaMult*out_pixs[upLineWdthPtr+i]);
				}
			}
			
			//Zamian pikseli góra/dó³
			if(in_iWebGLInstanceID->fpixelStoreiUFYW)
			{
				for(i=0;i<in_cellSize;i++)
				{
					tmppixel[i] = out_pixs[upLineWdthPtr+i];
					out_pixs[upLineWdthPtr+i] = out_pixs[downWidhtPointer+i];
					out_pixs[downWidhtPointer+i]=tmppixel[i];
				}
			}
		}
	}
	if(in_height%2)
	{
		if( in_isNotFromArrayBuffer)
		{
			downline=in_height/2;
			for (x=0; x<in_width; x++)
			{
				downWidhtPointer=downline*in_width*in_cellSize+x*in_cellSize;
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
				out_pixs[downWidhtPointer+3]=0xFF-out_pixs[downWidhtPointer+3];
#endif
				/*swap blue & red*/
				tmppixel2=out_pixs[downWidhtPointer];
				out_pixs[downWidhtPointer]  =out_pixs[downWidhtPointer+2];
				out_pixs[downWidhtPointer+2]=tmppixel2;
			}
		}
		if(in_iWebGLInstanceID->fpixelStoreiUPAW && alphaPos)
		{
			slim_double alphaMult;
			downline=in_height/2;
			for (x=0; x<in_width; x++)
			{
				downWidhtPointer=downline*in_width*in_cellSize+x*in_cellSize;
				alphaMult=(slim_double) out_pixs[downWidhtPointer+alphaPos];
				alphaMult/=255;
				for(i=0;i<in_cellSize-1;i++)
				{
					out_pixs[downWidhtPointer+i]=(slim_byte) (alphaMult*out_pixs[downWidhtPointer+i]);
				}
			}
		}
	}
}
static void prepareTexImageArrayPixels(TWEBGLinstanceID* in_iWebGLInstanceID,slim_int in_width,slim_int in_height,slim_opaque inout_pixels,slim_int in_cellSize,slim_bool in_isNotFromArrayBuffer,slim_int in_format,slim_int type)
{
	slim_int  downline,  x, y,i;
	slim_byte tmppixel[4];
	slim_byte* out_pixs= (slim_byte*)inout_pixels;
	slim_int downWidhtPointer,upLineWdthPtr;
	slim_byte tmppixel2;
	slim_int alphaPos=0;
	slim_bool ab=!in_isNotFromArrayBuffer;

	if(in_format==WEBGL_RGBA)
		alphaPos=3;
	else if(in_format==WEBGL_LUMINANCE_ALPHA)
		alphaPos=1;
	for (y=0; y<in_height/2; y++)
				{
		downline = in_height-y-1;
		for (x=0; x<in_width; x++)
		{
			downWidhtPointer=downline*in_width*in_cellSize+x*in_cellSize;
			upLineWdthPtr=y*in_width*in_cellSize+x*in_cellSize;
			if(in_isNotFromArrayBuffer)
			{
				/*Browser image pixel format to RGBA*/
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
				out_pixs[downWidhtPointer+3]=0xFF-out_pixs[downWidhtPointer+3];
				out_pixs[upLineWdthPtr+3]=0xFF-out_pixs[upLineWdthPtr+3];
#endif
				
				/*if(in_iWebGLInstanceID->fpixelStoreiUCCW==WEBGL_BROWSER_DEFAULT_WEBGL)
				{*/
					/*swap blue & red*/
					//Zamiana kolorów w pikselu na dole
					tmppixel2=out_pixs[downWidhtPointer];
					out_pixs[downWidhtPointer]=out_pixs[downWidhtPointer+2];
					out_pixs[downWidhtPointer+2]=tmppixel2;

					//Zamiana kolorów w pikselu na górze
					tmppixel2=out_pixs[upLineWdthPtr];
					out_pixs[upLineWdthPtr]=out_pixs[upLineWdthPtr+2];
					out_pixs[upLineWdthPtr+2]=tmppixel2;
				/*}*/

			}
			if(in_iWebGLInstanceID->fpixelStoreiUPAW && alphaPos)
			{
				slim_double alphaMult=(slim_double) out_pixs[downWidhtPointer+alphaPos];
				slim_double uPalphaMult=(slim_double) out_pixs[upLineWdthPtr+alphaPos];
				alphaMult/=255;
				uPalphaMult/=255;
				for(i=0;i<in_cellSize-1;i++)
				{
					out_pixs[downWidhtPointer+i]=(slim_byte) (alphaMult*out_pixs[downWidhtPointer+i]);
					out_pixs[upLineWdthPtr+i]=(slim_byte) (uPalphaMult*out_pixs[upLineWdthPtr+i]);
				}
			}	
			

			//Zamian pikseli góra/dó³
			if(in_iWebGLInstanceID->fpixelStoreiUFYW)
			{
				for(i=0;i<in_cellSize;i++)
				{
					tmppixel[i] = out_pixs[upLineWdthPtr+i];
					out_pixs[upLineWdthPtr+i] = out_pixs[downWidhtPointer+i];
					out_pixs[downWidhtPointer+i]=tmppixel[i];
				}
			}
			
			/*if(in_iWebGLInstanceID->fpixelStoreiUFYW)
			{
				for(i=0;i<in_cellSize;i++)
					out_pixs[upLineWdthPtr+i] = out_pixs[widhtPointer+i];
			}*/
	/*		if(in_isNotFromArrayBuffer)
			{
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
			//	tmppixel[3]=0xFF-tmppixel[3];
#endif
				if(in_iWebGLInstanceID->fpixelStoreiUCCW==WEBGL_BROWSER_DEFAULT_WEBGL)
				{
					/ *swap blue & green* /
					tmppixel2=tmppixel[0];
					tmppixel[0]=tmppixel[2];
					tmppixel[2]=tmppixel2;
				}
			}*/
		/*	if(in_iWebGLInstanceID->fpixelStoreiUPAW && alphaPos)
			{
				slim_double alphaMult=(slim_double) tmppixel[alphaPos];
				alphaMult/=255;
				for(i=0;i<in_cellSize-1;i++)
					tmppixel[i]=(slim_byte) alphaMult*tmppixel[i];
			}
			if(in_iWebGLInstanceID->fpixelStoreiUFYW)
				{
				for(i=0;i<in_cellSize;i++)
					out_pixs[widhtPointer+i] = tmppixel[i];
				}*/
		/*	else*/
		/*	{
				for(i=0;i<in_cellSize;i++)
					out_pixs[upLineWdthPtr+i] = tmppixel[i];
			}*/
		}
	}
	if(in_height%2)
	{
		if( in_isNotFromArrayBuffer)
		{
			downline=in_height/2;
			for (x=0; x<in_width; x++)
			{
				downWidhtPointer=downline*in_width*in_cellSize+x*in_cellSize;
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
				out_pixs[downWidhtPointer+3]=0xFF-out_pixs[downWidhtPointer+3];
#endif
				/*if(in_iWebGLInstanceID->fpixelStoreiUCCW==WEBGL_BROWSER_DEFAULT_WEBGL)
				{*/
					/*swap blue & red*/
					tmppixel2=out_pixs[downWidhtPointer];
					out_pixs[downWidhtPointer]  =out_pixs[downWidhtPointer+2];
					out_pixs[downWidhtPointer+2]=tmppixel2;
			/*	}*/
			}
		}
		if(in_iWebGLInstanceID->fpixelStoreiUPAW && alphaPos)
		{
			slim_double alphaMult;
			downline=in_height/2;
			for (x=0; x<in_width; x++)
			{
				downWidhtPointer=downline*in_width*in_cellSize+x*in_cellSize;
				alphaMult=(slim_double) out_pixs[downWidhtPointer+alphaPos];
				alphaMult/=255;
				for(i=0;i<in_cellSize-1;i++)
				{
					out_pixs[downWidhtPointer+i]=(slim_byte) (alphaMult*out_pixs[downWidhtPointer+i]);
				}
			}
		}

	}
	
}
void
DOM712_Method_texImage2D(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	TDOMValue value;
	TDOMBindClass *bind_class;
	TDOMObj dom_obj;
	slim_bool is_dom_obj;
	slim_int iftype;
	slim_int args_len, err;
	slim_double sx, sy, sw, sh, dx, dy, dw, dh, intrinsic_width, intrinsic_height;
	slim_bool finite;
	/* HTMLImageElement */
	TWWWImage src_image;
	TWWWPixelMap *src_pixmap;
#ifndef WIN32
	TWWWPixelMap newPixmap;
#endif
	slim_int target;
	slim_int level;
	slim_int internalformat;
	slim_int format;
	slim_int type;
	void*                   mask;
	void*                   plt;
	slim_byte*              pixel;
	slim_int width, height, border;
	slim_handle hWebGLInstanceID,hWebGLtexture;
	TWEBGLinstanceID* iWebGLInstanceID;
	TDOMObj element_obj;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_texImage2D);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method texImage2D()"));
    SLIM_DP(("DOM712_Method_texImage2D"));
#endif
    /*
                                                                             void texImage2D(GLenum target,   GLint level,           GLenum internalformat,           GLsizei width,        GLsizei height,              GLint border, GLenum format, GLenum type, ArrayBufferView pixels);
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in long level, in unsigned long internalformat, in unsigned long format, in unsigned long type, in HTMLVideoElement video}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in long level, in unsigned long internalformat, in unsigned long format, in unsigned long type, in HTMLVideoElement video}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in long level, in unsigned long internalformat, in unsigned long format, in unsigned long type, in HTMLVideoElement video}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in long level, in unsigned long internalformat, in unsigned long format, in unsigned long type, in HTMLVideoElement video}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in long level, in unsigned long internalformat, in unsigned long format, in unsigned long type, in HTMLVideoElement video}, exceptions = {}
     */
#ifdef SLIM_CONFIG_USE_WEBGL
    if (!(TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_texImage2D->fArgs))
            SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "texImage2D()");

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
                return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &level)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
		}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &internalformat)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch(target)
        {
		case WEBGL_TEXTURE_2D:
                {
				slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTexture2D);
				if(!textures[iWebGLInstanceID->factiveTexture])
				{
					slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
					goto invalid_operation;
				}
				hWebGLtexture=textures[iWebGLInstanceID->factiveTexture];
				slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
			}
			break;
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_X:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Y:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Z:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_X:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Y:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Z:
                {
				slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
				if(!textures[iWebGLInstanceID->factiveTexture])
				{
					slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
					goto invalid_operation;
				}
				hWebGLtexture=textures[iWebGLInstanceID->factiveTexture];
				slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
			}
			break;
		default:
			goto invalid_enum;
	}
	switch(internalformat)
	{
	case WEBGL_RGBA:
	case WEBGL_RGB:
	case WEBGL_ALPHA:
	case WEBGL_LUMINANCE:
	case WEBGL_LUMINANCE_ALPHA:
		break;
	default:
		goto invalid_enum;
	}
    err = TDOMArgs_GetDOMObj(in_argv, 8, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &format)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			 slim_handle_unlock(hWebGLInstanceID);
			return;
	}
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			 slim_handle_unlock(hWebGLInstanceID);
			return;
		}
	}
    else{
        WebGLArrayInfo * info;
        slim_handle hinfo;
        slim_byte *array;
		slim_int bytesToRead;
		slim_int cellSize=0;
		slim_bool isNPOT;

        iftype = TDOMObj_GetInterface(engine_class, element_obj);

        if (!isWebGLArray(iftype)) {
			goto end;
		}

        if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &width)) {
			goto memory_error;
		}
        if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &height)) {
			goto memory_error;
		}
        if (!TDOMArgs_ToNumber(in_engine, in_argv, 5, &border)) {
			goto memory_error;;
		}
        if (!TDOMArgs_ToNumber(in_engine, in_argv, 6, &format)) {
			goto memory_error;
		}
        if (!TDOMArgs_ToNumber(in_engine, in_argv, 7, &type)) { 
			goto memory_error;
		}
		if(width<0 || height<0 || width<0 || height <0 || level<0)
		{
			goto invalid_value;
		}
		switch(type)
		{
		case WEBGL_UNSIGNED_BYTE:
			break;
		case WEBGL_UNSIGNED_SHORT_4_4_4_4:
		case WEBGL_UNSIGNED_SHORT_5_5_5_1:
			if(format!=WEBGL_RGBA)
				goto invalid_operation;
			break;
		case WEBGL_UNSIGNED_SHORT_5_6_5:
			if(format!=WEBGL_RGB)
				goto invalid_operation;
			break;
		default:
			goto invalid_enum;
		}
		switch(format)
		{
		case WEBGL_RGBA:
		case WEBGL_RGB:
		case WEBGL_ALPHA:
		case WEBGL_LUMINANCE:
		case WEBGL_LUMINANCE_ALPHA:
			break;
		default:
			goto invalid_enum;
		}
		if(border!=0)
		{
			goto invalid_value;
		}

		if((width>1 && width%2)  || (height>1 && height%2))
				{
			isNPOT=slim_true;
		}
		else
		{
			isNPOT=slim_false;
		}
		{
			TWEBGLTexture* iWebGLTexture=slim_handle_lock(hWebGLtexture);
			iWebGLTexture->fisNPOT=isNPOT;
			iWebGLTexture->fwidth=width;
			iWebGLTexture->fheight=height;
			iWebGLTexture->fformat=format;
			iWebGLTexture->ftype=type;
			slim_handle_unlock(hWebGLtexture);
		}

		if(type==WEBGL_UNSIGNED_BYTE)
		{
			if(format==WEBGL_RGBA)
				cellSize=4;
			else if(format==WEBGL_RGB)
				cellSize=3;
			else if(format==WEBGL_LUMINANCE || format==WEBGL_ALPHA)
				cellSize=1;
			else if (format==WEBGL_LUMINANCE_ALPHA)
				cellSize=2;
		}
		else
			cellSize=2;

		hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
		info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
		bytesToRead=cellSize*width*height;
		if(bytesToRead>info->fbyteLength)
		{
			slim_handle_unlock(hinfo);
			goto invalid_operation;
		}

        array=(slim_byte*)slim_handle_lock(info->farray);

		prepareTexImagePixels(iWebGLInstanceID,width,height,(slim_opaque) array+info->fbyteOffset,cellSize,slim_false,format);
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
        glTexImage2D(target,level,internalformat,width,height,border,format,type,(slim_opaque) array+info->fbyteOffset);
        slim_handle_unlock(info->farray);
        slim_handle_unlock(hinfo);
	}
    if (err != SLIM_E_OK || !element_obj) {
        TDOMArgs_GetItem(in_argv, 5, &value);
        if (TDOMValue_IsObj(&value))
        {

			switch(type)
			{
			case WEBGL_UNSIGNED_BYTE:
				break;
			case WEBGL_UNSIGNED_SHORT_4_4_4_4:
			case WEBGL_UNSIGNED_SHORT_5_5_5_1:
				if(format!=WEBGL_RGBA)
					goto invalid_operation;
				break;
			case WEBGL_UNSIGNED_SHORT_5_6_5:
				if(format!=WEBGL_RGB)
					goto invalid_operation;
				break;
			default:
				goto invalid_enum;
			}
			switch(format)
			{
			case WEBGL_RGBA:
			case WEBGL_RGB:
			case WEBGL_ALPHA:
			case WEBGL_LUMINANCE:
			case WEBGL_LUMINANCE_ALPHA:
				break;
			default:
				goto invalid_enum;
			}
            dom_obj = TDOMValue_GetObj(&value);
            is_dom_obj = TDOMObj_IsDOMObj(engine_class, dom_obj);
            if (is_dom_obj) {
                iftype = TDOMObj_GetInterface(engine_class, dom_obj);
           
                if (SLIM_DOM1_IF_HTMLImageElement==iftype)
                {
					slim_int cellsize=0;
					slim_bool isNPOT;
					if(DOMUtil_IsDirtyImage(in_engine, dom_obj))
					{
						TScriptEngine_ThrowSOPSecurityException(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}

					err = DOMUtil_GetDrawImageRects(in_engine, in_obj, in_argv, &args_len, &sx, &sy, &sw, &sh, &dx, &dy, &dw, &dh, &finite);
					if (err == SLIM_E_NOTFOUND) {
						slim_handle_unlock(hWebGLInstanceID);	
						return;
					}
					if (!finite) {
						TScriptEngine_SetReturn_void(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					err = DOMUtil_GetWWWImageInfo(engine_class, dom_obj, &src_image, &intrinsic_width, &intrinsic_height);
					if (err == SLIM_E_GENERIC) {
							TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
							slim_handle_unlock(hWebGLInstanceID);
							return;
					} else if (err == SLIM_E_WOULDBLOCK) {
							TScriptEngine_WouldBlock(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							return;
					} else if (err == SLIM_E_INVAL) {
							TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
							slim_handle_unlock(hWebGLInstanceID);
							return;
					}
					SLIM_ASSERT(err == SLIM_E_OK);

					height=(slim_int)intrinsic_height;
					width=(slim_int)intrinsic_width;
#ifndef WIN32
					if(height>width)
						width=height;
					else
						height=width;
#endif
						if(width<0 || height<0 || (((width>1 && width%2) || (height>1 && height%2)) && level>0 ))
					{
						goto invalid_value;
					}

					if((width>1 && width%2) || (height>1 && height%2))
					{
						isNPOT=slim_true;
					}
					else
					{
						isNPOT=slim_false;
					}
					{
						TWEBGLTexture* iWebGLTexture=slim_handle_lock(hWebGLtexture);
						iWebGLTexture->fisNPOT=isNPOT;
						iWebGLTexture->fwidth=width;
						iWebGLTexture->fheight=height;
						iWebGLTexture->fformat=format;
						iWebGLTexture->ftype=type;
						slim_handle_unlock(hWebGLtexture);
					}
					
                    src_pixmap = TWWWImage_LockPixelMap(src_image, (*src_image)->fCurFrame);
#ifdef SLIM_CONFIG_DEBUG
                    SLIM_DP(("PixelMap Format: %d", src_pixmap->fPixelMapType));
#endif
#ifndef WIN32
					TWWWPixelMap_InitializePixelMap(&newPixmap, SLIM_WWWPIXMAP_ARGB32,
						width, height, src_pixmap);
					pixel = (slim_byte*)TWWWPixelMap_LockPixel(&newPixmap, &mask, &plt);
#else
					pixel = (slim_byte*)TWWWPixelMap_LockPixel(src_pixmap, &mask, &plt);
#endif
                    switch(type)
                    {

						case WEBGL_UNSIGNED_BYTE:
							if(format==WEBGL_RGB)
								cellsize=3;
							else if(format==WEBGL_RGBA)
								cellsize=4;
							else
								cellsize=1;
							break;
						case WEBGL_UNSIGNED_SHORT_4_4_4_4:
						case WEBGL_UNSIGNED_SHORT_5_5_5_1:
						case WEBGL_UNSIGNED_SHORT_5_6_5:
							cellsize=2;
							break;
						default:
							cellsize=0;
							break;
					}
                    if(cellsize)
                    {
					
                        slim_handle hpixels;
                        slim_opaque pixels;
                        height=src_pixmap->fHeight;
						width=src_pixmap->fWidth;
						hpixels=slim_handle_alloc(width*height*4);
						if(!hpixels){
							TScriptEngine_SetMemoryError(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							return;
						}
                        pixels=(slim_opaque)slim_handle_lock(hpixels);
						slim_memcpy(pixels,pixel,width*height*4);


						
						prepareTexImagePixels(iWebGLInstanceID,width,height,pixels,4,slim_true,WEBGL_RGBA);
						switch(type)
						{
						case WEBGL_UNSIGNED_BYTE:
							if(format==WEBGL_RGB)
							{
								format=WEBGL_RGBA;
								prepareTexImagePixelsRGBA_RGB(width,height,pixels);
							}
							break;
						case WEBGL_UNSIGNED_SHORT_4_4_4_4:
							prepareTexImagePixelsRGBA_4_4_4_4(width,height,pixels);
							break;
						case WEBGL_UNSIGNED_SHORT_5_5_5_1:
							prepareTexImagePixelsRGBA_5_5_5_1(width,height,pixels);
							break;
						case WEBGL_UNSIGNED_SHORT_5_6_5:
							prepareTexImagePixelsRGBA_5_6_5(width,height,pixels);
							break;
						default:
							cellsize=0;
						break;
						}
						WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
						glTexImage2D(target, level, internalformat,width,height,0, format, type, pixels);
				
                        slim_handle_unlock(hpixels);
                        slim_handle_free(hpixels);
					}
#ifndef WIN32
                    TWWWPixelMap_UnlockPixel(&newPixmap);
					TWWWPixelMap_Finalize(&newPixmap);
#else
					TWWWPixelMap_UnlockPixel(src_pixmap);
#endif

                    TWWWImage_UnlockPixelMap(src_image, (*src_image)->fCurFrame);

				}
				else if(iftype==SLIM_DOM1_IF_HTMLCanvasElement)
				{
					slim_bool dirty;
					TDOMObj_IsDirtyCanvas(in_engine,dom_obj,&dirty);
					if(dirty)
					{
						TScriptEngine_ThrowSOPSecurityException(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					else
					{
						iTWWWCanvas *icanvas;
						TWWWCanvas tcanvas;
						slim_int cellsize=0;
						slim_bool isNPOT;
						if (!DOMUtil_GetWWWCanvasInfo(in_engine, dom_obj, &tcanvas, &intrinsic_width, &intrinsic_height)) {
							  return;
						}
						if (tcanvas == slim_nil) {
							  return;
						}
						height=(slim_int)intrinsic_height;
						width=(slim_int)intrinsic_width;
						if(width<0 || height<0 || (((width>1 && width%2) || (height>1 && height%2)) && level>0 ))
						{
							goto invalid_value;
						}
						if((width>1 && width%2) || (height>1 && height%2))
						{
							isNPOT=slim_true;
						}
						else
						{
							isNPOT=slim_false;
						}
							{
							slim_handle texList;
							slim_handle* textures;
							if(target==WEBGL_TEXTURE_2D)
								texList=iWebGLInstanceID->fbindedTexture2D;
							else
								texList=iWebGLInstanceID->fbindedTextureCM;
							textures=(slim_handle*)slim_handle_lock(texList);
							if(textures[iWebGLInstanceID->factiveTexture])
								{
									TWEBGLTexture* iWebGLTexture=slim_handle_lock(textures[iWebGLInstanceID->factiveTexture]);
									iWebGLTexture->fisNPOT=isNPOT;
									iWebGLTexture->fwidth=width;
									iWebGLTexture->fheight=height;
									iWebGLTexture->fformat=format;
									iWebGLTexture->ftype=type;
									slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
								}
							else
							{
								webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
								slim_handle_unlock(hWebGLInstanceID);
								slim_handle_unlock(texList);
								TScriptEngine_SetReturn_void(in_engine);
								return;
							}
							slim_handle_unlock(texList);
							}
						icanvas = TWWWCanvas_Lock(tcanvas);
						pixel = (slim_byte*)TWWWPixelMap_LockPixel(&icanvas->fPixelMap, &mask, &plt);

						switch(type)
						{
							case WEBGL_BYTE:
							case WEBGL_UNSIGNED_BYTE:
								cellsize=1;
								break;
							case WEBGL_SHORT:
							case WEBGL_UNSIGNED_SHORT:
							case WEBGL_UNSIGNED_SHORT_4_4_4_4:
							case WEBGL_UNSIGNED_SHORT_5_5_5_1:
							case WEBGL_UNSIGNED_SHORT_5_6_5:
								cellsize=2;
								break;
							case WEBGL_FLOAT:
							case WEBGL_INT:
							case WEBGL_UNSIGNED_INT:
								cellsize=4;
								break;
							default:
								cellsize=0;
								break;
						}
						if(cellsize)
						{
							slim_handle hpixels=slim_handle_alloc(width*height*cellsize*4);
							slim_opaque pixels=(slim_opaque)slim_handle_lock(hpixels);
							if(!hpixels){
								TScriptEngine_SetMemoryError(in_engine);
								slim_handle_unlock(hWebGLInstanceID);
								return;
							}
							slim_memcpy(pixels,pixel,width*height*cellsize*4);

							prepareTexImagePixels(iWebGLInstanceID,width,height,pixels,4,slim_true,WEBGL_RGBA);
							WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
							glTexImage2D(target, level, internalformat,width,height,0, format, type, pixels);
							
							slim_handle_unlock(hpixels);
							slim_handle_free(hpixels);
						}
                        TWWWPixelMap_UnlockPixel(&icanvas->fPixelMap);
						TWWWCanvas_Unlock(tcanvas);
						TScriptEngine_SetReturn_void(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
				}
				else{
					TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
					slim_handle_unlock(hWebGLInstanceID);
                return;
				}
			}
	}
    else
    {
		slim_bool isNPOT;
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &width)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &height)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 5, &border)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 6, &format)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 7, &type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		if(width<0 || height<0 || (((width>1 && width%2) || (height>1 && height%2)) && level>0 ))
		{
		goto invalid_value;
			}
			switch(type)
			{
			case WEBGL_UNSIGNED_BYTE:
				break;
			case WEBGL_UNSIGNED_SHORT_4_4_4_4:
			case WEBGL_UNSIGNED_SHORT_5_5_5_1:
				if(format!=WEBGL_RGBA)
					goto invalid_operation;
				break;
			case WEBGL_UNSIGNED_SHORT_5_6_5:
				if(format!=WEBGL_RGB)
					goto invalid_operation;
				break;
			default:
				goto invalid_enum;
			}
			switch(format)
			{
			case WEBGL_RGBA:
			case WEBGL_RGB:
			case WEBGL_ALPHA:
			case WEBGL_LUMINANCE:
			case WEBGL_LUMINANCE_ALPHA:
				break;
			default:
				goto invalid_enum;
			}

			
			if(border!=0)
			{
				goto invalid_value;
			}

			if((width>1 && width%2) || (height>1 && height%2))
			{
				isNPOT=slim_true;
			}
			else
			{
				isNPOT=slim_false;
			}
				
			{
			TWEBGLTexture* iWebGLTexture=slim_handle_lock(hWebGLtexture);
			iWebGLTexture->fisNPOT=isNPOT;
			iWebGLTexture->fwidth=width;
			iWebGLTexture->fheight=height;
			iWebGLTexture->fformat=format;
			iWebGLTexture->ftype=type;
			slim_handle_unlock(hWebGLtexture);
			}
			
			{
				slim_int cellSize;
				switch(type)
				{
				case WEBGL_UNSIGNED_BYTE:
					if(format==WEBGL_RGB)
						cellSize=3;
					else if(format==WEBGL_RGBA)
						cellSize=4;
					else if (format==WEBGL_LUMINANCE_ALPHA)
						cellSize=2;
					else
						cellSize=1;
					break;
				case WEBGL_UNSIGNED_SHORT_4_4_4_4:
				case WEBGL_UNSIGNED_SHORT_5_5_5_1:
				case WEBGL_UNSIGNED_SHORT_5_6_5:
					cellSize=2;
					break;
				default:
					cellSize=0;
							break;
				}
				if(cellSize)
				{
					slim_tiny* buf =slim_memory_zeroalloc(width*height*cellSize);
					if(!buf){
						TScriptEngine_SetMemoryError(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}
					WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
					glTexImage2D(target,level,internalformat,width,height,border,format,type,(slim_opaque)buf);
					slim_memory_free(buf);
				}
			}
		}
	}
	goto end;
invalid_operation:
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		goto end;
invalid_enum:
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		goto end;
invalid_value:
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		goto end;
memory_error:
		TScriptEngine_SetMemoryError(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
end:
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
		return;
#else
        /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "texImage2D()");
        TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_texParameterf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target,pname;
    slim_double param;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_texParameterf);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method texParameterf()"));
    SLIM_DP(("DOM712_Method_texParameterf"));
#endif
        /*
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in unsigned long pname, in float param}, exceptions = {}
         */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_texParameterf->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "texParameterf()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &pname)) { 
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &param, &finite)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch(target){
	case WEBGL_TEXTURE_2D:
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTexture2D);
			if(!textures[iWebGLInstanceID->factiveTexture])
			{
				slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				TScriptEngine_SetReturn_null(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
			else
			{
				TWEBGLTexture* iwebgltexture=slim_handle_lock(textures[iWebGLInstanceID->factiveTexture]);
				if(iwebgltexture->fremoved)
				{
					slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
					slim_handle_unlock(hWebGLInstanceID);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
				slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
				}
			slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
			break;
		}
	case WEBGL_TEXTURE_CUBE_MAP:
		{
			slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
			if(!textures[iWebGLInstanceID->factiveTexture])
			{
				slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
				TScriptEngine_SetReturn_null(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
			else
			{
				TWEBGLTexture* iwebgltexture=slim_handle_lock(textures[iWebGLInstanceID->factiveTexture]);
				if(iwebgltexture->fremoved)
				{
					slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
					slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(hWebGLInstanceID);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
				slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
			}
			slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
			break;
		}
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	switch(pname){
	case WEBGL_TEXTURE_MAG_FILTER:
	case WEBGL_TEXTURE_MIN_FILTER:
	case WEBGL_TEXTURE_WRAP_S:
	case WEBGL_TEXTURE_WRAP_T:
		break;
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	/*if(!iWebGLInstanceID->texture)
	{
		iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
	}
	else
	{*/
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glTexParameterf(target,pname,(slim_float)param);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	/*}*/
    TScriptEngine_SetReturn_void(in_engine);
	slim_handle_unlock(hWebGLInstanceID);
#else
        /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "texParameterf()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_texParameteri(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target;
    slim_int pname;
    slim_int param;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_texParameteri);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method texParameteri()"));
    SLIM_DP(("DOM712_Method_texParameteri"));
#endif
    /*
		WebGLRenderingContext     retval = void, args = {in unsigned long target, in unsigned long pname, in long param}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_texParameteri->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "texParameteri()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
                
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &pname)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &param)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	switch(target)
    {
		case WEBGL_TEXTURE_2D:
			{
				slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTexture2D);
				if(!textures[iWebGLInstanceID->factiveTexture])
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
					slim_handle_unlock(hWebGLInstanceID);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
				else
				{
					TWEBGLTexture* iwebgltexture=slim_handle_lock(textures[iWebGLInstanceID->factiveTexture]);
					if(iwebgltexture->fremoved)
					{
						slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
						slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
						slim_handle_unlock(hWebGLInstanceID);
						TScriptEngine_SetReturn_void(in_engine);
						return;
					}
					slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
				}
				slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
			}
			break;
		case WEBGL_TEXTURE_CUBE_MAP:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_X:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Y:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Z:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_X:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Y:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Z:
			{
				slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
				if(!textures[iWebGLInstanceID->factiveTexture])
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
					slim_handle_unlock(hWebGLInstanceID);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
				else
				{
					TWEBGLTexture* iwebgltexture=slim_handle_lock(textures[iWebGLInstanceID->factiveTexture]);
					if(iwebgltexture->fremoved)
					{
						slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
						slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
						slim_handle_unlock(hWebGLInstanceID);
						TScriptEngine_SetReturn_void(in_engine);
						return;
					}
					slim_handle_unlock(textures[iWebGLInstanceID->factiveTexture]);
				}
				slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
			}
			break;
		case 0:
			break;
		default:
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;	
	}
	switch(pname){
	case WEBGL_TEXTURE_MAG_FILTER:
	case WEBGL_TEXTURE_MIN_FILTER:
	case WEBGL_TEXTURE_WRAP_S:
	case WEBGL_TEXTURE_WRAP_T:
	case 0:
		break;
	default :
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glTexParameteri(target,pname,param);

#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
        /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "texParameteri()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_texSubImage2D(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int target,level,xoffset,yoffset,width=0,height=0,format,type;
    slim_int err,iftype;
	slim_handle hWebGLInstanceID,hWebGLTexture;
	TWEBGLinstanceID* iWebGLInstanceID;
	TWEBGLTexture* iWebGLTexture;
    WebGLArrayInfo* info;
    slim_byte* array;
    slim_handle hinfo;
    TDOMObj element_obj;
    TScriptEngineClass *engine_class=TScriptEngine_Class(in_engine);
    TDOMBindClass *bind_class;
	slim_int byteOffset=0;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_texSubImage2D);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method texSubImage2D()"));
    SLIM_DP(("DOM712_Method_texSubImage2D"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in long level, in long xoffset, in long yoffset, in unsigned long format, in unsigned long type, in HTMLVideoElement video}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in long level, in long xoffset, in long yoffset, in unsigned long format, in unsigned long type, in HTMLVideoElement video}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in long level, in long xoffset, in long yoffset, in unsigned long format, in unsigned long type, in HTMLVideoElement video}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in long level, in long xoffset, in long yoffset, in unsigned long format, in unsigned long type, in HTMLVideoElement video}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long target, in long level, in long xoffset, in long yoffset, in unsigned long format, in unsigned long type, in HTMLVideoElement video}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_texSubImage2D->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "texSubImage2D()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &target)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &level)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &xoffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &yoffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(TDOMArgs_Length(in_argv)==7)
	{
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &format)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		}

		if (!TDOMArgs_ToNumber(in_engine, in_argv, 5, &type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		}
	}
	else
	{
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &width)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		}
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 5, &height)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		}

		if (!TDOMArgs_ToNumber(in_engine, in_argv, 6, &format)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				return;
		}

		if (!TDOMArgs_ToNumber(in_engine, in_argv, 7, &type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		}
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	if(xoffset<0 || yoffset<0 || width<0 || height<0 || level<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	switch(format)
	{
		case WEBGL_RGBA:
		case WEBGL_RGB:
		case WEBGL_ALPHA:
		case WEBGL_LUMINANCE:
		case WEBGL_LUMINANCE_ALPHA:
			break;
		default:
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;
	}

	if(!(type==WEBGL_UNSIGNED_BYTE || type==WEBGL_UNSIGNED_SHORT_4_4_4_4 || type==WEBGL_UNSIGNED_SHORT_5_5_5_1 || type==WEBGL_UNSIGNED_SHORT_5_6_5))
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
        return;
	}

	switch(target)
	{
		case WEBGL_TEXTURE_2D:
			{
				slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTexture2D);
				if(!textures[iWebGLInstanceID->factiveTexture])
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(hWebGLInstanceID);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
				hWebGLTexture=textures[iWebGLInstanceID->factiveTexture];
				slim_handle_unlock(iWebGLInstanceID->fbindedTexture2D);
			}
			break;
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_X:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Y:
		case WEBGL_TEXTURE_CUBE_MAP_POSITIVE_Z:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_X:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Y:
		case WEBGL_TEXTURE_CUBE_MAP_NEGATIVE_Z:
			{
				slim_handle* textures=(slim_handle*)slim_handle_lock(iWebGLInstanceID->fbindedTextureCM);
				if(!textures[iWebGLInstanceID->factiveTexture])
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(hWebGLInstanceID);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
				hWebGLTexture=textures[iWebGLInstanceID->factiveTexture];
				slim_handle_unlock(iWebGLInstanceID->fbindedTextureCM);
			}
			break;
		default:
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
			slim_handle_unlock(hWebGLInstanceID);
			TScriptEngine_SetReturn_void(in_engine);
			return;	
	}

	err = TDOMArgs_GetDOMObj(in_argv, 6, &element_obj);
    if (err != SLIM_E_OK || !element_obj) 
	{
		slim_int bytesToRead=0;
		slim_int cellSize=0;
		err = TDOMArgs_GetDOMObj(in_argv, 8, &element_obj);
		if (err != SLIM_E_OK || !element_obj) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			slim_handle_unlock(hWebGLInstanceID);  
			return;
		}
		iftype = TDOMObj_GetInterface(engine_class, element_obj);

		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		if (!isWebGLArray(iftype)) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);  
			return;
		}
		hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
		info=(WebGLArrayInfo*) slim_handle_lock(hinfo);

		if(type==WEBGL_UNSIGNED_BYTE)
		{
			if(format==WEBGL_RGBA)
				cellSize=4;
			else if(format==WEBGL_RGB)
				cellSize=3;
			else if(format==WEBGL_LUMINANCE || format==WEBGL_ALPHA)
				cellSize=1;
			else if (format==WEBGL_LUMINANCE_ALPHA)
				cellSize=2;
		}
		else
			cellSize=2;

		bytesToRead=cellSize*width*height;
		if(bytesToRead>info->fbyteLength)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			slim_handle_unlock(hWebGLInstanceID);
			slim_handle_unlock(hinfo);   
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		array=(slim_byte*)slim_handle_lock(info->farray);
		byteOffset=info->fbyteOffset;
		slim_handle_unlock(hinfo);

		iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);

		if(format!=iWebGLTexture->fformat || type!=iWebGLTexture->ftype )
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		}
		else if(xoffset+width>iWebGLTexture->fwidth || yoffset+height>iWebGLTexture->fheight )
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		else
		{
			prepareTexImagePixels(iWebGLInstanceID,width,height,(slim_opaque)(array+byteOffset),cellSize,slim_false,format);
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glTexSubImage2D(target,level,xoffset,yoffset,width,height,format,type,(slim_opaque)(array+byteOffset));
		}
		slim_handle_unlock(hWebGLTexture);
	
		slim_handle_unlock(info->farray);
	}
	else
	{
		iftype = TDOMObj_GetInterface(engine_class, element_obj);
		switch (iftype)
         {
			case SLIM_DOM1_IF_HTMLCanvasElement:
			{
				slim_bool dirty;
				TDOMObj_IsDirtyCanvas(in_engine,element_obj,&dirty);
				if(dirty)
				{
					TScriptEngine_ThrowSOPSecurityException(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
                    return;
				}
				else
				{
					iTWWWCanvas *icanvas;
					TWWWCanvas tcanvas;
					slim_int cellsize=0;
					slim_double intrinsic_width,intrinsic_height;
					void*                   mask;
					void*                   plt;
					slim_byte*              pixel;

					
					if (!DOMUtil_GetWWWCanvasInfo(in_engine, element_obj, &tcanvas, &intrinsic_width, &intrinsic_height)) {
                                            return;
					}
					if (tcanvas == slim_nil) {
                       return;
					}
					height=(slim_int)intrinsic_height;
					width=(slim_int)intrinsic_width;
					if(width<0 || height<0)
					{
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
						slim_handle_unlock(hWebGLInstanceID);
						TScriptEngine_SetReturn_void(in_engine);
                        return;
					}

					icanvas = TWWWCanvas_Lock(tcanvas);
					pixel = (slim_byte*)TWWWPixelMap_LockPixel(&icanvas->fPixelMap, &mask, &plt);

					switch(type)
					{
					case WEBGL_BYTE:
					case WEBGL_UNSIGNED_BYTE:
						cellsize=1;
						break;
					case WEBGL_SHORT:
					case WEBGL_UNSIGNED_SHORT:
							case WEBGL_UNSIGNED_SHORT_4_4_4_4:
							case WEBGL_UNSIGNED_SHORT_5_5_5_1:
							case WEBGL_UNSIGNED_SHORT_5_6_5:
						cellsize=2;
						break;
					case WEBGL_FLOAT:
					case WEBGL_INT:
					case WEBGL_UNSIGNED_INT:
						cellsize=4;
						break;
					default:
						cellsize=0;
						break;
					}
					if(cellsize)
					{
						iWebGLTexture=(TWEBGLTexture*)slim_handle_lock(hWebGLTexture);
						if(format!=iWebGLTexture->fformat || type!=iWebGLTexture->ftype )
						{
							webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
						}
						else if(xoffset+width>iWebGLTexture->fwidth || yoffset+height>iWebGLTexture->fheight )
						{
							webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
						}
						else
						{
							if(!(type==WEBGL_UNSIGNED_BYTE || type==WEBGL_UNSIGNED_SHORT_4_4_4_4 || type==WEBGL_UNSIGNED_SHORT_5_5_5_1 || type==WEBGL_UNSIGNED_SHORT_5_6_5))
							{
								webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
								slim_handle_unlock(hWebGLInstanceID);
								slim_handle_unlock(hinfo);
								TScriptEngine_SetReturn_void(in_engine);
								TWWWPixelMap_UnlockPixel(&icanvas->fPixelMap);
								TWWWCanvas_Unlock(tcanvas);
								slim_handle_unlock(hWebGLTexture);
								return;
							}
							else if (!(format==WEBGL_RGBA || format==WEBGL_RGB || format==WEBGL_ALPHA || format== WEBGL_LUMINANCE || format==WEBGL_LUMINANCE_ALPHA))
							{
								webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
								slim_handle_unlock(hWebGLInstanceID);
								slim_handle_unlock(hinfo);
								TScriptEngine_SetReturn_void(in_engine);
								TWWWPixelMap_UnlockPixel(&icanvas->fPixelMap);
								TWWWCanvas_Unlock(tcanvas);
								slim_handle_unlock(hWebGLTexture);
								return;
							}
							else 
							{
								slim_handle hpixels=slim_handle_alloc(width*height*cellsize*4);
								slim_opaque pixels=(slim_opaque)slim_handle_lock(hpixels);
								if(!hpixels){
									TScriptEngine_SetMemoryError(in_engine);
									slim_handle_unlock(hWebGLInstanceID);
									slim_handle_unlock(hinfo);
									slim_handle_unlock(hWebGLTexture);
									return;
								}
								slim_memcpy(pixels,pixel,width*height*cellsize*4);
								prepareTexImagePixels(iWebGLInstanceID,width,height,pixels,4,slim_true,WEBGL_RGBA);
								WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
								glTexSubImage2D(target,level,xoffset,yoffset,width,height,format,type,pixels);
								slim_handle_unlock(hpixels);
								slim_handle_free(hpixels);
								TWWWPixelMap_UnlockPixel(&icanvas->fPixelMap);
								TWWWCanvas_Unlock(tcanvas);
							}
						}
						slim_handle_unlock(hWebGLTexture);
					}
					else
					{
						TWWWPixelMap_UnlockPixel(&icanvas->fPixelMap);
						TWWWCanvas_Unlock(tcanvas);
					}
				}
			}
			break;
			case SLIM_DOM1_IF_HTMLImageElement: 
				{
					TWWWPixelMap *src_pixmap;
					TWWWImage src_image;
					slim_int args_len;
					slim_double sx,sy,sw,sh,dx,dy,dw,dh;
					slim_int cellsize=0;
					slim_double intrinsic_width,intrinsic_height;
					slim_bool finite;
					void*                   mask;
					void*                   plt;
					slim_byte*              pixel;
					slim_bool isNPOT;
					if(DOMUtil_IsDirtyImage(in_engine, element_obj))
					{
						TScriptEngine_ThrowSOPSecurityException(in_engine);
						slim_handle_unlock(hWebGLInstanceID);
						return;
					}

					err = DOMUtil_GetDrawImageRects(in_engine, in_obj, in_argv, &args_len, &sx, &sy, &sw, &sh, &dx, &dy, &dw, &dh, &finite);
					if (err == SLIM_E_NOTFOUND) {
					return;
					}
					if (!finite) {
					TScriptEngine_SetReturn_void(in_engine);
					return;
					}
					err = DOMUtil_GetWWWImageInfo(engine_class, element_obj, &src_image, &intrinsic_width, &intrinsic_height);
					if (err == SLIM_E_GENERIC) {
							TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
							slim_handle_unlock(hWebGLInstanceID);
							return;
					} else if (err == SLIM_E_WOULDBLOCK) {
							TScriptEngine_WouldBlock(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							return;
					} else if (err == SLIM_E_INVAL) {
							TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
							slim_handle_unlock(hWebGLInstanceID);
							return;
					}
					SLIM_ASSERT(err == SLIM_E_OK);

					height=(slim_int)intrinsic_height;
					width=(slim_int)intrinsic_width;
					if(width<0 || height<0 || (((width>1 && width%2) || (height>1 && height%2))&& level>0 ))
					{
						webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
						slim_handle_unlock(hWebGLInstanceID);
						TScriptEngine_SetReturn_void(in_engine);
						return;
					}

					if((width>1 && width%2) || (height>1 && height%2))
					{
						isNPOT=slim_true;
					}
					else
					{
						isNPOT=slim_false;
					}
					{
						TWEBGLTexture* iWebGLTexture=slim_handle_lock(hWebGLTexture);
						iWebGLTexture->fisNPOT=isNPOT;
						iWebGLTexture->fwidth=width;
						iWebGLTexture->fheight=height;
						iWebGLTexture->fformat=format;
						iWebGLTexture->ftype=type;
						slim_handle_unlock(hWebGLTexture);
					}
					
					src_pixmap = TWWWImage_LockPixelMap(src_image, (*src_image)->fCurFrame);
#ifdef SLIM_CONFIG_DEBUG
					SLIM_DP(("PixelMap Format: %d", src_pixmap->fPixelMapType));
#endif
					pixel = (slim_byte*)TWWWPixelMap_LockPixel(src_pixmap, &mask, &plt);

					switch(type)
					{
						case WEBGL_BYTE:
						case WEBGL_UNSIGNED_BYTE:
							cellsize=1;
							break;
						case WEBGL_SHORT:
						case WEBGL_UNSIGNED_SHORT:
						case WEBGL_UNSIGNED_SHORT_4_4_4_4:
						case WEBGL_UNSIGNED_SHORT_5_5_5_1:
						case WEBGL_UNSIGNED_SHORT_5_6_5:
							cellsize=2;
							break;
						case WEBGL_FLOAT:
						case WEBGL_INT:
						case WEBGL_UNSIGNED_INT:
							cellsize=4;
							break;
						default:
							cellsize=0;
							break;
					}
					if(cellsize)
					{
						slim_handle hpixels=slim_handle_alloc(width*height*cellsize*4);
						slim_opaque pixels=(slim_opaque)slim_handle_lock(hpixels);
						if(!hpixels){
							TScriptEngine_SetMemoryError(in_engine);
							slim_handle_unlock(hWebGLInstanceID);
							slim_handle_unlock(hinfo);
							slim_handle_unlock(hWebGLTexture);
							return;
								}
						slim_memcpy(pixels,pixel,width*height*cellsize*4);

						prepareTexImagePixels(iWebGLInstanceID,width,height,pixels,4,slim_true,WEBGL_RGBA);
						WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
						glTexSubImage2D(target,level,xoffset,yoffset,width,height,format,type,pixels);
						slim_handle_unlock(hpixels);
						slim_handle_free(hpixels);
					}
					TWWWPixelMap_UnlockPixel(src_pixmap);
					TWWWImage_UnlockPixelMap(src_image, (*src_image)->fCurFrame);
			}
			break;
			default:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
            return;
		}
	}
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "texSubImage2D()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
		TScriptEngineClass *engine_class;
		engine_class = TScriptEngine_Class(in_engine);

		SLIM_ENTER(DOM712_Method_toString);
		SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method toString()"));
        /*
           ArrayBuffer               retval = DOMString, args = {}, exceptions = {}
           ArrayBufferView           retval = DOMString, args = {}, exceptions = {}
           Int8Array                 retval = DOMString, args = {}, exceptions = {}
           Uint8Array                retval = DOMString, args = {}, exceptions = {}
           Int16Array                retval = DOMString, args = {}, exceptions = {}
           Uint16Array               retval = DOMString, args = {}, exceptions = {}
           Int32Array                retval = DOMString, args = {}, exceptions = {}
           Uint32Array               retval = DOMString, args = {}, exceptions = {}
           Float32Array              retval = DOMString, args = {}, exceptions = {}
           Float64Array              retval = DOMString, args = {}, exceptions = {}
           DataView                  retval = DOMString, args = {}, exceptions = {}
           WebGLContextAttributes    retval = DOMString, args = {}, exceptions = {}
           WebGLObject               retval = DOMString, args = {}, exceptions = {}
           WebGLBuffer               retval = DOMString, args = {}, exceptions = {}
           WebGLFramebuffer          retval = DOMString, args = {}, exceptions = {}
           WebGLProgram              retval = DOMString, args = {}, exceptions = {}
           WebGLRenderbuffer         retval = DOMString, args = {}, exceptions = {}
           WebGLShader               retval = DOMString, args = {}, exceptions = {}
           WebGLTexture              retval = DOMString, args = {}, exceptions = {}
           WebGLUniformLocation      retval = DOMString, args = {}, exceptions = {}
           WebGLActiveInfo           retval = DOMString, args = {}, exceptions = {}
           WebGLRenderingContext     retval = DOMString, args = {}, exceptions = {}
           WebGLContextEvent         retval = DOMString, args = {}, exceptions = {}
         */


        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_toString->fArgs) {

                slim_int iftype = TDOMObj_GetInterface(engine_class, in_obj);
                TDOMString str;
                TDOMStringFormatCookie cookie;
                TDOMBindClass *bind_class;
                TDOMBind *bind;
                slim_char *cs;
                bind_class = TScriptEngineClass_GetBindClass(engine_class);
                bind = TDOMObj_GetBind(engine_class, in_obj);
                str = DOMString_NewCS(SLIM_T("[object "));
                if (!str)
			goto to_string_nomemory;
                TDOMString_StartFormat(str, &cookie);
                cs = slim_nil;
                if (bind_class->fObjNameProc)
			cs = (*bind_class->fObjNameProc)(bind, in_obj);
                if (!cs)
			cs = DOMBind_GetIFName(bind_class, iftype);
                if (!TDOMString_FormatCS(str, &cookie, cs))
			goto to_string_format_nomemory;
                if (!TDOMString_FormatCS(str, &cookie, SLIM_T("]")))
			goto to_string_format_nomemory;
                TDOMString_EndFormat(str, &cookie);
                if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
                        SLIM_ASSERT(0); /* ugh!; nothing to do ? */
		}
                return;

to_string_format_nomemory:
                TDOMString_EndFormat(str, &cookie);
                TDOMString_Delete(str);
to_string_nomemory:
                TScriptEngine_SetMemoryError(in_engine);

                return;
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "toString()");
	}
        TScriptEngine_SetReturn_void(in_engine);
}


void
DOM712_Method_uniform1f(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_double x;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int err;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hUniform;
	TWEBGLUniform* iUniform;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform1f);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform1f()"));
    SLIM_DP(("DOM712_Method_uniform1f"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in float x}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform1f->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform1f()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL

    if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
            return;
	}
    if (!finite) {
        TScriptEngine_SetReturn_void(in_engine);
            return;
	}

    err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
	}
    

    if ( SLIM_DOM712_IF_WebGLUniformLocation!=TDOMObj_GetInterface(engine_class, element_obj)) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
	}
    hUniform= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iUniform=(TWEBGLUniform*)slim_handle_lock(hUniform);
	location=iUniform->location;
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iUniform->fprogram!=iWebGLInstanceID->fcurrentProgram)
	{	
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hUniform);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	slim_handle_unlock(hUniform);
	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform1f(location,(GLfloat)x);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
    TScriptEngine_SetReturn_void(in_engine);
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform1f()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform1fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int err;
    WebGLArrayInfo *info;
    slim_byte* array;
    slim_handle hinfo;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int locationLinkId,locationArraySize,locationSize,locationType;
	slim_handle hlocationProgram;
	slim_bool isArray=slim_false;
	TDOMValue v;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	 SLIM_ENTER(DOM712_Method_uniform1fv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform1fv()"));
    SLIM_DP(("DOM712_Method_uniform1fv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<float> v}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<float> v}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform1fv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform1fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetLocationValue(in_engine,0,2,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationType,&location,&locationSize);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

	TDOMArgs_GetItemAfterToString(in_argv, 1,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}
	if(!isArray)
	{
		slim_int err2 = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,3, &element_obj);
		    if (err2 != SLIM_E_OK || !element_obj) 
			{
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
	}

	if(!hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	else if(err==SLIM_E_OK && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId || locationType!=WEBGL_FLOAT))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

        /*Get FloatArray value: */
    if (isArray || !element_obj) 
	{
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);
		
		arrayLength=String_Contains(message,name->fLength);
		if(arrayLength>0 && name->fLength>0)
		{
			if(arrayLength<=locationSize)
			{
				slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
				slim_float* array;
				if(!harray){
					TDOMString_Unlock(name);
					TDOMString_Delete(name);
					TScriptEngine_SetMemoryError(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				array=(slim_float*)slim_handle_lock(harray);
				String_ToFloat32Array(message,name->fLength,array,arrayLength);
				if(location!=-1){
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glUniform1fv(location,arrayLength,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
				}
				slim_handle_unlock(harray);
				slim_handle_free(harray);
			}
			else
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			}
		}
		else
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
        
	if ( SLIM_DOM712_IF_Float32Array!= TDOMObj_GetInterface(engine_class, element_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=slim_handle_lock(info->farray);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
    if(location!=-1)
    {
		glUniform1fv(location,info->fcount,(GLfloat*) (array+info->fbyteOffset));
	}
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif   
    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform1fv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform1i(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int x;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
    TDOMBindClass *bind_class;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hUniform;
	TWEBGLUniform* iUniform;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG	
	SLIM_ENTER(DOM712_Method_uniform1i);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform1i()"));
    SLIM_DP(("DOM712_Method_uniform1i"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in long x}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform1i->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform1i()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &x)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, element_obj);

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM712_IF_WebGLUniformLocation, iftype)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hUniform= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iUniform=(TWEBGLUniform*)slim_handle_lock(hUniform);
	location=iUniform->location;

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iUniform->fprogram!=iWebGLInstanceID->fcurrentProgram || iUniform->flinkId!=iWebGLInstanceID->fcurrentLinkId)
	{	
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hUniform);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	slim_handle_unlock(hUniform);
	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform1i(location,x);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
    TScriptEngine_SetReturn_void(in_engine);
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform1i()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform1iv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int err;
    WebGLArrayInfo *info;
    slim_handle hinfo;
    slim_byte* array;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int locationLinkId,locationArraySize,locationType;
	slim_handle hlocationProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform1iv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform1iv()"));
    SLIM_DP(("DOM712_Method_uniform1iv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<long> v}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<long> v}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform1iv->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform1iv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get location value: */
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetLocationValue(in_engine,0,2,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationType,&location,slim_nil);

	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(!hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	if(locationType!=WEBGL_INT && locationType!=WEBGL_SAMPLER_2D && locationType!=WEBGL_SAMPLER_CUBE)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_OK && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
      
    /*Get Int32Array value: */
    err = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,3, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
        slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);
				
		arrayLength=String_Contains(message,name->fLength);
					
		if(arrayLength>0 && name->fLength)
		{
			if(arrayLength==1)
			{
				slim_handle harray=slim_handle_alloc(sizeof(slim_int)*arrayLength);
				slim_int* array;
				if(!harray){
					TDOMString_Unlock(name);
					TDOMString_Delete(name);
					TScriptEngine_SetMemoryError(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				array=(slim_int*)slim_handle_lock(harray);
				String_ToInt32Array(message,name->fLength,array,arrayLength);
				if(location!=-1){
					WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
					glUniform1iv(location,arrayLength,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
					checkError();
#endif
				}
				slim_handle_unlock(harray);
				slim_handle_free(harray);
			}
			else
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			}
		}
		else
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    
    if (SLIM_DOM712_IF_Int32Array!= TDOMObj_GetInterface(engine_class, element_obj))
    {
        TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
        return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*) slim_handle_lock(info->farray);
	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform1iv(location,info->fcount,(slim_int*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform1iv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform2f(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_double x,y;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hUniform;
	TWEBGLUniform* iUniform;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform2f);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform2f()"));
    SLIM_DP(("DOM712_Method_uniform2f"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in float x, in float y}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform2f->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform2f()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
        
	iftype = TDOMObj_GetInterface(engine_class, element_obj);

	if ( SLIM_DOM712_IF_WebGLUniformLocation!= iftype) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hUniform= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iUniform=(TWEBGLUniform*)slim_handle_lock(hUniform);
	location=iUniform->location;

    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iUniform->fprogram!=iWebGLInstanceID->fcurrentProgram || iUniform->flinkId!=iWebGLInstanceID->fcurrentLinkId)
	{	
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hUniform);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	slim_handle_unlock(hUniform);
	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform2f(location,(slim_float)x,(slim_float)y);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
    TScriptEngine_SetReturn_void(in_engine);
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform1f()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform2fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int err;
    WebGLArrayInfo *info;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_handle hinfo;
    slim_byte* array;
	slim_int locationLinkId,locationArraySize,locationType;
	slim_handle hlocationProgram;
	slim_bool isArray=slim_false;
	TDOMValue v;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform2fv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform2fv()"));
    SLIM_DP(("DOM712_Method_uniform2fv"));
#endif
        /*
           WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<float> v}, exceptions = {}
         */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform2fv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform2fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetLocationValue(in_engine,0,2,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationType,&location,slim_nil);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	TDOMArgs_GetItemAfterToString(in_argv, 1,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}
	if(!isArray)
	{
		slim_int err2 = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,3, &element_obj);
		if (err2 != SLIM_E_OK || !element_obj) 
		{
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
	}
	if(!hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	if(locationType!=WEBGL_FLOAT_VEC2)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(location!=0 && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId || locationType!=WEBGL_FLOAT_VEC2))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
        /*Get FloatArray value: */
	if (isArray || !element_obj) 
	{
        slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);
		
		arrayLength=String_Contains(message,name->fLength);
							
		if(arrayLength>=2 && arrayLength%2==0)
		{
			if((arrayLength/2)%2<=locationArraySize)
			{
				slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
				slim_float* array;
				if(!harray){
					TDOMString_Unlock(name);
					TDOMString_Delete(name);
					TScriptEngine_SetMemoryError(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				array=(slim_float*)slim_handle_lock(harray);
				String_ToFloat32Array(message,name->fLength,array,arrayLength);
				if(location!=-1){
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glUniform2fv(location,arrayLength/2,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif								
				}
				slim_handle_unlock(harray);
				slim_handle_free(harray);
			}
			else
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			}
		}
		else
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
        
    if ( SLIM_DOM712_IF_Float32Array!=TDOMObj_GetInterface(engine_class, element_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*) slim_handle_lock(info->farray);
	

	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform2fv(location,info->fcount/2,(slim_float*)(array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform2fv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform2i(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int x,y;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hUniform;
	TWEBGLUniform* iUniform;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG	
	SLIM_ENTER(DOM712_Method_uniform2i);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform2i()"));
    SLIM_DP(("DOM712_Method_uniform2i"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in long x, in long y}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform2i->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform2i()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &x)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &y)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
        
	iftype = TDOMObj_GetInterface(engine_class, element_obj);

	if ( SLIM_DOM712_IF_WebGLUniformLocation!=iftype) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hUniform= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iUniform=(TWEBGLUniform*)slim_handle_lock(hUniform);
	location=iUniform->location;
	
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iUniform->fprogram!=iWebGLInstanceID->fcurrentProgram || iUniform->flinkId!=iWebGLInstanceID->fcurrentLinkId)
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hUniform);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	slim_handle_unlock(hUniform);
	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform2i(location,x,y);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform2i()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform2iv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int err;
    WebGLArrayInfo *info;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_handle hinfo;
    slim_byte* array;
	slim_int locationLinkId,locationType,locationArraySize;
	slim_handle hlocationProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform2iv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform2iv()"));
    SLIM_DP(("DOM712_Method_uniform2iv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<long> v}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform2iv->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform2iv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get location value: */
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetLocationValue(in_engine,0,2,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationType,&location,slim_nil);

	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(!hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	if(locationType!=WEBGL_INT_VEC2)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_OK && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
        /*Get Int32Array value: */
    err = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,3, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);

		arrayLength=String_Contains(message,name->fLength);

		if(arrayLength>=2 && !(arrayLength%2))
		{
			slim_handle harray=slim_handle_alloc(sizeof(slim_int)*arrayLength);
			slim_int* array;
			if(!harray){
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
			array=(slim_int*)slim_handle_lock(harray);
			String_ToInt32Array(message,name->fLength,array,arrayLength);
			if(location!=-1){
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glUniform2iv(location,arrayLength/2,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
			}
			slim_handle_unlock(harray);
			slim_handle_free(harray);
		}
		else
		{
			hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
			iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
			slim_handle_unlock(hWebGLInstanceID);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
        return;
	}
    
    if (SLIM_DOM712_IF_Int32Array!= TDOMObj_GetInterface(engine_class, element_obj))
    {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*) slim_handle_lock(info->farray);
	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform2iv(location,info->fcount/2,(slim_int*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
    TScriptEngine_SetReturn_void(in_engine);
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform2iv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform3f(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_double x,y,z;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hUniform;
	TWEBGLUniform* iUniform;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG	
	SLIM_ENTER(DOM712_Method_uniform3f);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform3f()"));
    SLIM_DP(("DOM712_Method_uniform3f"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in float x, in float y, in float z}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform3f->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform3f()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &z, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    
    iftype = TDOMObj_GetInterface(engine_class, element_obj);

    if ( SLIM_DOM712_IF_WebGLUniformLocation!= iftype) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	hUniform= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iUniform=(TWEBGLUniform*)slim_handle_lock(hUniform);
	location=iUniform->location;
	
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iUniform->fprogram!=iWebGLInstanceID->fcurrentProgram || iUniform->flinkId!=iWebGLInstanceID->fcurrentLinkId)
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hUniform);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    slim_handle_unlock(hUniform);
	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform3f(location,(slim_float)x,(slim_float)y,(slim_float)z);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
    }
    TScriptEngine_SetReturn_void(in_engine);
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform3f()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform3fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int err;
    WebGLArrayInfo *info;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_handle hinfo;
    slim_byte* array;
	slim_int locationLinkId,locationArraySize,locationType;
	slim_handle hlocationProgram;
	slim_bool isArray=slim_false;
	TDOMValue v;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform3fv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform3fv()"));
    SLIM_DP(("DOM712_Method_uniform3fv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<float> v}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<float> v}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform3fv->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform3fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get location value: */
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetLocationValue(in_engine,0,2,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationType,&location,slim_nil);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	TDOMArgs_GetItemAfterToString(in_argv, 1,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}
	if(!isArray)
	{
		slim_int err2 = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,3, &element_obj);
		if (err2 != SLIM_E_OK || !element_obj) 
		{
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
	}
	if(!hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	if(locationType!=WEBGL_FLOAT_VEC3)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_OK && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId || locationType!=WEBGL_FLOAT_VEC3))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
        return;
	}
        /*Get FloatArray value: */
    if (isArray || !element_obj) 
	{
        slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);
		arrayLength=String_Contains(message,name->fLength);
							
		if(arrayLength>=3 && arrayLength%3==0)
		{
			if((arrayLength/3)%3<=locationArraySize)
			{
				slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
				slim_float* array;
				if(!harray){
					TDOMString_Unlock(name);
					TDOMString_Delete(name);
					TScriptEngine_SetMemoryError(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				array=(slim_float*)slim_handle_lock(harray);
				String_ToFloat32Array(message,name->fLength,array,arrayLength);

				if(location!=-1){
					WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
					glUniform3fv(location,arrayLength/3,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
					checkError();
#endif
				}
				slim_handle_unlock(harray);
				slim_handle_free(harray);
			}
			else
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			}
		}
		else
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    
    if ( SLIM_DOM712_IF_Float32Array!= TDOMObj_GetInterface(engine_class, element_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*) slim_handle_lock(info->farray);
	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform3fv(location,info->fcount/3,(slim_float*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform3fv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform3i(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int x,y,z;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hUniform;
	TWEBGLUniform* iUniform;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform3i);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform3i()"));
    SLIM_DP(("DOM712_Method_uniform3i"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in long x, in long y, in long z}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform3i->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform3i()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &x)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &y)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &z)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	iftype = TDOMObj_GetInterface(engine_class, element_obj);

	if (SLIM_DOM712_IF_WebGLUniformLocation!= iftype) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	hUniform= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iUniform=(TWEBGLUniform*)slim_handle_lock(hUniform);
	location=iUniform->location;
	
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iUniform->fprogram!=iWebGLInstanceID->fcurrentProgram || iUniform->flinkId!=iWebGLInstanceID->fcurrentLinkId)
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hUniform);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    slim_handle_unlock(hUniform);
	if(location!=-1){
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glUniform3i(location,x,y,z);
	
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	}        
    TScriptEngine_SetReturn_void(in_engine);
	slim_handle_unlock(hWebGLInstanceID);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform3i()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform3iv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int err;
    WebGLArrayInfo *info;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_handle hinfo;
    slim_byte* array;
	slim_int locationLinkId,locationArraySize,locationType;
	slim_handle hlocationProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform3iv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform3iv()"));
    SLIM_DP(("DOM712_Method_uniform3iv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<long> v}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform3iv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform3iv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
    /*Get location value: */
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetLocationValue(in_engine,0,2,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationType,&location,slim_nil);

	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(!hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}

	if(locationType!=WEBGL_INT_VEC3)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_OK && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
       
        /*Get Int32Array value: */
    err = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,3, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);
		
		arrayLength=String_Contains(message,name->fLength);
		
		if(arrayLength>=3 && !(arrayLength%3))
		{
			slim_handle harray=slim_handle_alloc(sizeof(slim_int)*arrayLength);
			slim_int* array;
			if(!harray){
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
				}
			array=(slim_int*)slim_handle_lock(harray);
			String_ToInt32Array(message,name->fLength,array,arrayLength);
			if(location!=-1){
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glUniform3iv(location,arrayLength/3,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
			}
			slim_handle_unlock(harray);
			slim_handle_free(harray);
		}
		else
		{
			hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
			iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
			slim_handle_unlock(hWebGLInstanceID);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
        return;
	}
    if ( SLIM_DOM712_IF_Int32Array!= TDOMObj_GetInterface(engine_class, element_obj))
    {
        TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
        return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*) slim_handle_lock(info->farray);

	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform3iv(location,info->fcount/3,(slim_int*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}

    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform3iv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform4f(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_double x,y,z,w;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hUniform;
	TWEBGLUniform* iUniform;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform4f);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform4f()"));
    SLIM_DP(("DOM712_Method_uniform4f"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in float x, in float y, in float z, in float w}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform4f->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform4f()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
	   TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &z, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &w, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

    err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
	}
    
    iftype = TDOMObj_GetInterface(engine_class, element_obj);

    if ( SLIM_DOM712_IF_WebGLUniformLocation!= iftype) {
            TScriptEngine_SetReturn_void(in_engine);
            return;
	}
	hUniform= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iUniform=(TWEBGLUniform*)slim_handle_lock(hUniform);
	location=iUniform->location;
	
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iUniform->fprogram!=iWebGLInstanceID->fcurrentProgram || iUniform->flinkId!=iWebGLInstanceID->fcurrentLinkId)
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hUniform);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	slim_handle_unlock(hUniform);
	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform4f(location,(slim_float)x,(slim_float)y,(slim_float)z,(slim_float)w);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform4f()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform4fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int err;
    WebGLArrayInfo *info;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_handle hinfo;
    slim_byte*array;
	slim_int locationLinkId,locationArraySize,locationType;
	slim_handle hlocationProgram;
	slim_bool isArray=slim_false;
	TDOMValue v;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform4fv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform4fv()"));
    SLIM_DP(("DOM712_Method_uniform4fv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<float> v}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform4fv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform4fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetLocationValue(in_engine,0,2,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationType,&location,slim_nil);
	if(err==SLIM_E_EXCEPTION)
	{
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	TDOMArgs_GetItemAfterToString(in_argv, 1,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}
	if(!isArray)
	{
		slim_int err2 = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,3, &element_obj);
		if (err2 != SLIM_E_OK || !element_obj) 
		{
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
	}
	if(!hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	if(locationType!=WEBGL_FLOAT_VEC4)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_OK && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId || locationType!=WEBGL_FLOAT_VEC4))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
        /*Get FloatArray value: */
    if (isArray || !element_obj) 
	{
        slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		message=TDOMString_Lock(name);
		
		arrayLength=String_Contains(message,name->fLength);
							
		if(arrayLength>=4 && arrayLength%4==0)
		{
			if((arrayLength/4)%4<=locationArraySize)
			{
				slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
				slim_float* array;
				if(!harray){
					TDOMString_Unlock(name);
					TDOMString_Delete(name);
					TScriptEngine_SetMemoryError(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				array=(slim_float*)slim_handle_lock(harray);
				String_ToFloat32Array(message,name->fLength,array,arrayLength);
				if(location!=-1){
					WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
					glUniform4fv(location,arrayLength/4,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
					checkError();
#endif
				}
				slim_handle_unlock(harray);
				slim_handle_free(harray);
			}
			else
			{
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
			}
		}
		else
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    
    if (SLIM_DOM712_IF_Float32Array!= TDOMObj_GetInterface(engine_class, element_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*) slim_handle_lock(info->farray);

	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform4fv(location,info->fcount/4,(slim_float*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform4fv()");
        TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform4i(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int x,y,z,w;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int iftype;
    slim_int err;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hUniform;
	TWEBGLUniform* iUniform;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform4i);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform4i()"));
    SLIM_DP(("DOM712_Method_uniform4i"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in long x, in long y, in long z, in long w}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform4i->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform4i()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &x)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &y)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &z)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &w)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
        
    iftype = TDOMObj_GetInterface(engine_class, element_obj);

    if ( SLIM_DOM712_IF_WebGLUniformLocation!= iftype) {
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	hUniform= TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
	iUniform=(TWEBGLUniform*)slim_handle_lock(hUniform);
	location=iUniform->location;
	
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(iUniform->fprogram!=iWebGLInstanceID->fcurrentProgram || iUniform->flinkId!=iWebGLInstanceID->fcurrentLinkId)
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_null(in_engine);
		slim_handle_unlock(hUniform);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    slim_handle_unlock(hUniform);
	if(location!=-1)
	{
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform4i(location,x,y,z,w);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform4i()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniform4iv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int location;
    TDOMObj element_obj;
    slim_int err;
    WebGLArrayInfo *info;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_handle hinfo;
    slim_byte* array;
	slim_int locationLinkId,locationType,locationArraySize;
	slim_handle hlocationProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniform4iv);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniform4iv()"));
	SLIM_DP(("DOM712_Method_uniform4iv"));
#endif
		/*
		WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in sequence<long> v}, exceptions = {}
		*/

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniform4iv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniform4iv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get location value: */
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	err=GetLocationValue(in_engine,0,2,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationType,&location,slim_nil);
	
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	if( !hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	else if(locationType!=WEBGL_INT_VEC4)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

	else if(err==SLIM_E_OK && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
		/*Get Int32Array value: */
    err = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,3, &element_obj);
    if (err != SLIM_E_OK || !element_obj) 
	{
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);
		
		arrayLength=String_Contains(message,name->fLength);
		
		if(arrayLength>=4 && !(arrayLength % 4))// || arrayLength/4 % 4))
		{
			if((arrayLength/4)%4!=2)
			{
				slim_handle harray=slim_handle_alloc(sizeof(slim_int)*arrayLength);
				slim_int* array;
				if(!harray){
					TDOMString_Unlock(name);
					TDOMString_Delete(name);
					TScriptEngine_SetMemoryError(in_engine);
					slim_handle_unlock(hWebGLInstanceID);
					return;
				}
				array=(slim_int*)slim_handle_lock(harray);
				String_ToInt32Array(message,name->fLength,array,arrayLength);
				if(location!=-1){
					WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
					glUniform4iv(location,arrayLength/4,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
					checkError();
#endif
				}
				slim_handle_unlock(harray);
				slim_handle_free(harray);
			}
			else
			{
				hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
				iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
				webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
	 			slim_handle_unlock(hWebGLInstanceID);
			}
		}
		else
		{
			hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
			iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
	 		slim_handle_unlock(hWebGLInstanceID);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
        TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
        return;
	}
    if (SLIM_DOM712_IF_Int32Array != TDOMObj_GetInterface(engine_class, element_obj))
    {
        TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
        return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*) slim_handle_lock(info->farray);

	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniform4iv(location,info->fcount/4,(slim_int*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniform4iv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniformMatrix2fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int location;
	TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
	slim_int err;
	WebGLArrayInfo *info;
	TDOMObj element_obj;
	GLboolean transponse;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hinfo;
	slim_byte* array;
	slim_int locationLinkId,locationtype,locationArraySize;
	slim_handle hlocationProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniformMatrix2fv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniformMatrix2fv()"));
    SLIM_DP(("DOM712_Method_uniformMatrix2fv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in boolean transpose, in sequence<float> value}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniformMatrix2fv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniformMatrix2fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get location value: */
	transponse=TDOMArgs_ToBoolean(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(transponse)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	err=GetLocationValue(in_engine,0,3,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationtype,&location,slim_nil);

	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(!hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if(locationtype!=WEBGL_FLOAT_MAT2)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_OK && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    err = TDOMArgs_GetDOMObjAfterToString(in_argv, 2,4, &element_obj);
    if (err != SLIM_E_OK || !element_obj) 
	{
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,2);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);

		arrayLength=String_Contains(message,name->fLength);
		if(arrayLength>=4 && arrayLength%4==0)
		{
			slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
			slim_float* array;
			if(!harray){
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
			}
			array=(slim_float*)slim_handle_lock(harray);
			String_ToFloat32Array(message,name->fLength,array,arrayLength);
			if(location!=-1){
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glUniformMatrix2fv(location,arrayLength/4,transponse,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				CheckError();
#endif
			}
			slim_handle_unlock(harray);
			slim_handle_free(harray);
		}
		else
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

    if (SLIM_DOM712_IF_Float32Array!=TDOMObj_GetInterface(engine_class, element_obj)) {
        TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
        return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*) slim_handle_lock(info->farray);
	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniformMatrix2fv(location,info->fcount/4,transponse,(GLfloat*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
	slim_handle_unlock(info->farray);
	slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniformMatrix2fv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniformMatrix3fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int location;
	TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
	slim_int err;
	WebGLArrayInfo *info;
	TDOMObj element_obj;
	slim_bool transponse;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hinfo;
	slim_byte* array;
	slim_int locationLinkId,locationArraySize,locationtype;
	slim_handle hlocationProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniformMatrix3fv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniformMatrix3fv()"));
    SLIM_DP(("DOM712_Method_uniformMatrix3fv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in boolean transpose, in sequence<float> value}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniformMatrix3fv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniformMatrix3fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	transponse=TDOMArgs_ToBoolean(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(transponse)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	err=GetLocationValue(in_engine,0,3,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationtype,&location,slim_nil);

	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if(!hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if(locationtype!=WEBGL_FLOAT_MAT3)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_OK && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    err = TDOMArgs_GetDOMObjAfterToString(in_argv, 2,4, &element_obj);
    if (err != SLIM_E_OK || !element_obj) 
	{
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,2);
		if (!name) {
		   TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
		   return;
		}
		message=TDOMString_Lock(name);

		arrayLength=String_Contains(message,name->fLength);
			   
		if(arrayLength>=9 && arrayLength%9==0)
		{
			slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
			slim_float* array;
			if(!harray){
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
				}
			array=(slim_float*)slim_handle_lock(harray);
			String_ToFloat32Array(message,name->fLength,array,arrayLength);
			if(location!=-1)
			{
				WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
				glUniformMatrix3fv(location,arrayLength/9,(unsigned char)transponse,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
			}
			slim_handle_unlock(harray);
			slim_handle_free(harray);
		}
		else
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	
	if ( SLIM_DOM712_IF_Float32Array!= TDOMObj_GetInterface(engine_class, element_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*) slim_handle_lock(info->farray);

	if(location!=-1){
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		glUniformMatrix3fv(location,info->fcount/9,(unsigned char)transponse,(slim_float*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
	}
    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniformMatrix3fv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_uniformMatrix4fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	GLint location;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
	slim_int err;
	WebGLArrayInfo *info;
	TDOMObj v;
	GLboolean transponse;
	slim_handle hinfo;
	slim_byte* array;
	slim_int locationLinkId,locationtype,locationArraySize;
	slim_handle hlocationProgram;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_uniformMatrix4fv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method uniformMatrix4fv()"));
    SLIM_DP(("DOM712_Method_uniformMatrix4fv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLUniformLocation location, in boolean transpose, in sequence<float> value}, exceptions = {}
     */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_uniformMatrix4fv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "uniformMatrix4fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	transponse=TDOMArgs_ToBoolean(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(transponse)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	err=GetLocationValue(in_engine,0,3,in_argv,&locationLinkId,&locationArraySize,slim_nil,&hlocationProgram,&locationtype,&location,slim_nil);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(!hlocationProgram)
	{
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}
	if(locationtype!=WEBGL_FLOAT_MAT4)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	else if(err==SLIM_E_OK && (hlocationProgram!=iWebGLInstanceID->fcurrentProgram || locationLinkId!=iWebGLInstanceID->fcurrentLinkId))
	{		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

	err = TDOMArgs_GetDOMObjAfterToString(in_argv, 2,4, &v);
    if (err != SLIM_E_OK || !v) {
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,2);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		message=TDOMString_Lock(name);
		
		arrayLength=String_Contains(message,name->fLength);
		
		if(arrayLength>=16 && arrayLength%16==0)
		{
			slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
			slim_float* array;
			if(!harray){
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
				}
			array=(slim_float*)slim_handle_lock(harray);
			String_ToFloat32Array(message,name->fLength,array,arrayLength);
			if(location!=-1){
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glUniformMatrix4fv(location,arrayLength/16,transponse,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			}
			slim_handle_unlock(harray);
			slim_handle_free(harray);
		}
		else
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    
    if (SLIM_DOM712_IF_Float32Array!= TDOMObj_GetInterface(engine_class, v)) {
        TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
        return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,v);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*) slim_handle_lock(info->farray);

    if(info->fcount>0)
    {

		if(location!=-1){
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glUniformMatrix4fv(location,info->fcount/16,transponse,(GLfloat*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			}
	}
    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);

#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "uniformMatrix4fv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_useProgram(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int program,linkid;
	slim_handle hWebGLInstanceID,hprogram;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int err;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_useProgram);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method useProgram()"));
	SLIM_DP(("DOM712_Method_useProgram"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {in WebGLProgram program}, exceptions = {}
	 */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_useProgram->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "useProgram()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
        /*Get Program value: */
	err=GetProgramValue(in_engine,0,1,in_argv,&hprogram);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	else if(err==SLIM_E_OK || err==SLIM_E_NOTSUPPORTED)
	{
		hWebGLInstanceID = TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
		if(hprogram)
		{
			if(hprogram==iWebGLInstanceID->fcurrentProgram)
			{
				slim_handle_unlock(hWebGLInstanceID);
                TScriptEngine_SetReturn_void(in_engine);
                return;
			}
			else
			{
				TWEBGLProgram* iprogram;
				slim_int linkStatus;
				iprogram=slim_handle_lock(hprogram);
				if(iprogram->fremoved)
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(hWebGLInstanceID);
					slim_handle_unlock(hprogram);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
				program=iprogram->fprogram;
				glGetProgramiv(program,WEBGL_LINK_STATUS,&linkStatus);
				if(!linkStatus)
				{
					webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
					slim_handle_unlock(hWebGLInstanceID);
					slim_handle_unlock(hprogram);
					TScriptEngine_SetReturn_void(in_engine);
					return;
				}
				linkid=iprogram->flinkId;
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(hprogram);
			}
		}
		else 
		{
			program=0;
			linkid=0;
		}
		if(iWebGLInstanceID->fcurrentProgram && iWebGLInstanceID->fcurrentProgram!=hprogram)
		{
			TWEBGLProgram* iprogram=slim_handle_lock(iWebGLInstanceID->fcurrentProgram);
			if(iprogram->ftoRemove)
			{
				glDeleteProgram(iprogram->fprogram);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
				iprogram->ftoRemove=slim_false;
				iprogram->fremoved=slim_true;
				if(iprogram->fAScount)
				{
					slim_int i;
					slim_handle* shaders=slim_handle_lock(iprogram->fASList);
					TWEBGLShader*ishader;
					for(i=0;i<iprogram->fAScount;i++)
					{
						ishader=slim_handle_lock(shaders[i]);
						if(ishader->ftoRemove)
						{
							glDeleteShader(ishader->fshader);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
							checkError();
#endif
							ishader->ftoRemove=slim_false;
							ishader->fremoved=slim_true;
						}
						slim_handle_unlock(shaders[i]);

					}
					slim_handle_unlock(iprogram->fASList);
				}
			}
			slim_handle_unlock(iWebGLInstanceID->fcurrentProgram);
		}

		iWebGLInstanceID->fcurrentLinkId=linkid;
		iWebGLInstanceID->fcurrentProgram=hprogram;
		if(err==SLIM_E_OK || err==SLIM_E_NOTSUPPORTED){
			glUseProgram(program);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
		}
		slim_handle_unlock(hWebGLInstanceID);
	}
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "useProgram()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_validateProgram(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int program;
	slim_handle hWebGLInstanceID,hprogram;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_int err;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_validateProgram);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method validateProgram()"));
    SLIM_DP(("DOM712_Method_validateProgram"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in WebGLProgram program}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_validateProgram->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "validateProgram()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	err=GetProgramValue(in_engine,0,1,in_argv,&hprogram);
	if(err==SLIM_E_EXCEPTION)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	else if (err==SLIM_E_OK)
	{
		hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
		iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
		if(hprogram)
		{
			TWEBGLProgram* iprogram=slim_handle_lock(hprogram);
			program=iprogram->fprogram;
			WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
			glValidateProgram(program);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			slim_handle_unlock(hprogram);
		}
		slim_handle_unlock(hWebGLInstanceID);
	}
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "validateProgram()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_valueOf);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method valueOf()"));
    SLIM_DP(("DOM712_Method_valueOf"));
#endif
    /*
       ArrayBuffer               retval = DOMString, args = {}, exceptions = {}
       ArrayBufferView           retval = DOMString, args = {}, exceptions = {}
       Int8Array                 retval = DOMString, args = {}, exceptions = {}
       Uint8Array                retval = DOMString, args = {}, exceptions = {}
       Int16Array                retval = DOMString, args = {}, exceptions = {}
       Uint16Array               retval = DOMString, args = {}, exceptions = {}
       Int32Array                retval = DOMString, args = {}, exceptions = {}
       Uint32Array               retval = DOMString, args = {}, exceptions = {}
       Float32Array              retval = DOMString, args = {}, exceptions = {}
       Float64Array              retval = DOMString, args = {}, exceptions = {}
       DataView                  retval = DOMString, args = {}, exceptions = {}
       WebGLContextAttributes    retval = DOMString, args = {}, exceptions = {}
       WebGLObject               retval = DOMString, args = {}, exceptions = {}
       WebGLBuffer               retval = DOMString, args = {}, exceptions = {}
       WebGLFramebuffer          retval = DOMString, args = {}, exceptions = {}
       WebGLProgram              retval = DOMString, args = {}, exceptions = {}
       WebGLRenderbuffer         retval = DOMString, args = {}, exceptions = {}
       WebGLShader               retval = DOMString, args = {}, exceptions = {}
       WebGLTexture              retval = DOMString, args = {}, exceptions = {}
       WebGLUniformLocation      retval = DOMString, args = {}, exceptions = {}
       WebGLActiveInfo           retval = DOMString, args = {}, exceptions = {}
       WebGLRenderingContext     retval = DOMString, args = {}, exceptions = {}
       WebGLContextEvent         retval = DOMString, args = {}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_valueOf->fArgs) {
        DOM0_Method_toString(in_engine, in_obj, in_function, in_argv);
        return;
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "valueOf()");
	}
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM712_Method_vertexAttrib1f(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int indx;
    slim_double x;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_vertexAttrib1f);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method vertexAttrib1f()"));
    SLIM_DP(("DOM712_Method_vertexAttrib1f"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in float x}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_vertexAttrib1f->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "vertexAttrib1f()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &indx)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(indx<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
	}
	else
	{
	//	slim_int val;
		WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
/*		glGetIntegerv(WEBGL_MAX_VERTEX_ATTRIBS,&val);*/
		if(indx>15)
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		else{
			glVertexAttrib1f(indx,(slim_float)x);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
		}
	}	
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "vertexAttrib1f()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_vertexAttrib1fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_int indx;
	TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
	slim_int err;
	WebGLArrayInfo *info;
	TDOMObj element_obj;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
	slim_handle hinfo;
	slim_byte * array;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_vertexAttrib1fv);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method vertexAttrib1fv()"));
	SLIM_DP(("DOM712_Method_vertexAttrib1fv"));
#endif
	/*
	   WebGLRenderingContext     retval = void, args = {in unsigned long indx, in sequence<float> values}, exceptions = {}
	   WebGLRenderingContext     retval = void, args = {in unsigned long indx, in sequence<float> values}, exceptions = {}
	 */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_vertexAttrib1fv->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "vertexAttrib1fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &indx)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	{
		/*slim_int val;
		glGetIntegerv(WEBGL_MAX_VERTEX_ATTRIBS,&val);*/
		if(indx<0 || indx>15)
		{
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
	}
	slim_handle_unlock(hWebGLInstanceID);


	err = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,2, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		message=TDOMString_Lock(name);
		
		arrayLength=String_Contains(message,name->fLength);
		
		if(arrayLength>0 && name->fLength>0)
		{
			slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
			slim_float* array;
			if(!harray){
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
				}
			array=(slim_float*)slim_handle_lock(harray);
			String_ToFloat32Array(message,name->fLength,array,arrayLength);
			hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
			iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
			glVertexAttrib1fv(indx,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			slim_handle_unlock(harray);
			slim_handle_free(harray);
		}
		else
		{
			hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
			iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		}
		slim_handle_unlock(hWebGLInstanceID);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
        TScriptEngine_SetReturn_void(in_engine);
        return;
	}

    if (SLIM_DOM712_IF_Float32Array!= TDOMObj_GetInterface(engine_class, element_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*)slim_handle_lock(info->farray);
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	glVertexAttrib1fv(indx,(slim_float*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "vertexAttrib1fv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_vertexAttrib2f(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int indx;
    slim_double x,y;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_vertexAttrib2f);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method vertexAttrib2f()"));
    SLIM_DP(("DOM712_Method_vertexAttrib2f"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in float x, in float y}, exceptions = {}
     */

        if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_vertexAttrib2f->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "vertexAttrib2f()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &indx)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
            return;
	}

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);

	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	if(indx<0 || indx>15)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
    if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */  
		return;
	}
    if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
        slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	glVertexAttrib2f(indx,(slim_float)x,(slim_float)y);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "vertexAttrib2f()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_vertexAttrib2fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int indx;
    TScriptEngineClass  * 	engine_class = TScriptEngine_Class(in_engine);
    slim_int err;
    WebGLArrayInfo *info;
    TDOMObj element_obj;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_handle hinfo;
    slim_byte* array;
//	slim_int val;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_vertexAttrib2fv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method vertexAttrib2fv()"));
    SLIM_DP(("DOM712_Method_vertexAttrib2fv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in sequence<float> values}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in sequence<float> values}, exceptions = {}
         */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_vertexAttrib2fv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "vertexAttrib2fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL

    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &indx)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
            return;
	}

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	if(indx<0 || indx>15)
	{
		
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
 	err = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,2, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);
		
		arrayLength=String_Contains(message,name->fLength);
		
		if(arrayLength>1)
		{
			slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
			slim_float* array;
			if(!harray){
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
				}
			array=(slim_float*)slim_handle_lock(harray);
			String_ToFloat32Array(message,name->fLength,array,arrayLength);
			glVertexAttrib2fv(indx,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
				slim_handle_unlock(hWebGLInstanceID);
				slim_handle_unlock(harray);
				slim_handle_free(harray);
			}
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
            TScriptEngine_SetReturn_void(in_engine);
            return;
		}

        if (SLIM_DOM712_IF_Float32Array!= TDOMObj_GetInterface(engine_class, element_obj))
		{
		    TScriptEngine_SetReturn_void(in_engine);
		    return;
		}
        hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
        info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
        array=(slim_byte*)slim_handle_lock(info->farray);
		glVertexAttrib2fv(indx,(slim_float*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
		checkError();
#endif
        slim_handle_unlock(info->farray);
        slim_handle_unlock(hinfo);
		slim_handle_unlock(hWebGLInstanceID);
        TScriptEngine_SetReturn_void(in_engine);
#else
        /* Ugh!: N/A */
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "vertexAttrib2fv()");
        TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_vertexAttrib3f(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int indx;
    slim_double x,y,z;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
//	slim_int val;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_vertexAttrib3f);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method vertexAttrib3f()"));
    SLIM_DP(("DOM712_Method_vertexAttrib3f"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in float x, in float y, in float z}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_vertexAttrib3f->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "vertexAttrib3f()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &indx)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
            return;
	}

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	/*glGetIntegerv(WEBGL_MAX_VERTEX_ATTRIBS,&val);*/
	if(indx<0 || indx>15)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &z, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

	glVertexAttrib3f(indx,(GLfloat)x,(GLfloat)y,(GLfloat)z);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
        /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "vertexAttrib3f()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_vertexAttrib3fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int indx;
    TScriptEngineClass  * engine_class=TScriptEngine_Class(in_engine);
    slim_int err;
    WebGLArrayInfo *info;
    TDOMObj element_obj;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_handle hinfo;
    slim_byte * array;
//	slim_int val;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_vertexAttrib3fv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method vertexAttrib3fv()"));
    SLIM_DP(("DOM712_Method_vertexAttrib3fv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in sequence<float> values}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in sequence<float> values}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_vertexAttrib3fv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "vertexAttrib3fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &indx)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	
	if(indx<0 || indx>15)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
 	err = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,2, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);
		
		arrayLength=String_Contains(message,name->fLength);
		
		if(arrayLength>2)
		{
			slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
			slim_float* array;
			if(!harray){
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
				}
			array=(slim_float*)slim_handle_lock(harray);
			String_ToFloat32Array(message,name->fLength,array,arrayLength);
			glVertexAttrib3fv(indx,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			slim_handle_unlock(hWebGLInstanceID);
			slim_handle_unlock(harray);
			slim_handle_free(harray);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

    if (SLIM_DOM712_IF_Float32Array!= TDOMObj_GetInterface(engine_class, element_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*)slim_handle_lock(info->farray);

	glVertexAttrib3fv(indx,(slim_float*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif	
    slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "vertexAttrib3fv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_vertexAttrib4f(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int indx;
    slim_double x,y,z,w;
    slim_bool finite;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
//	slim_int val;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_vertexAttrib4f);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method vertexAttrib4f()"));
    SLIM_DP(("DOM712_Method_vertexAttrib4f"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in float x, in float y, in float z, in float w}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_vertexAttrib4f->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "vertexAttrib4f()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &indx)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
         return;
	}

	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	/*glGetIntegerv(WEBGL_MAX_VERTEX_ATTRIBS,&val);*/
	if(indx<0 || indx>15)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!finite) {
        TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
        slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!finite) {
        TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
        slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &z, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!finite) {
        TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
        slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &w, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!finite) {
        TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	glVertexAttrib4f(indx,(slim_float)x,(slim_float)y,(slim_float)z,(slim_float)w);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "vertexAttrib4f()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_vertexAttrib4fv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int indx;
    TScriptEngineClass  * engine_class = TScriptEngine_Class(in_engine);
    slim_int err;
    WebGLArrayInfo *info;
    TDOMObj element_obj;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
    slim_handle hinfo;
    slim_byte* array;
//	slim_int val;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_vertexAttrib4fv);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method vertexAttrib4fv()"));
    SLIM_DP(("DOM712_Method_vertexAttrib4fv"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in sequence<float> values}, exceptions = {}
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in sequence<float> values}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_vertexAttrib4fv->fArgs) {
	} else {
                SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "vertexAttrib4fv()");
	}
#ifdef SLIM_CONFIG_USE_WEBGL

    if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &indx)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(engine_class,in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	/*glGetIntegerv(WEBGL_MAX_VERTEX_ATTRIBS,&val);*/
	if(indx<0 || indx>15)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

 	err = TDOMArgs_GetDOMObjAfterToString(in_argv, 1,2, &element_obj);
    if (err != SLIM_E_OK || !element_obj) {
		slim_char* message;
		slim_int arrayLength;
		TDOMString name=TDOMArgs_ToString(in_engine,in_argv,1);
		if (!name) {
			TScriptEngine_SetReturn_void(in_engine);
			slim_handle_unlock(hWebGLInstanceID);
			return;
		}
		message=TDOMString_Lock(name);
		arrayLength=String_Contains(message,name->fLength);
		
		if(arrayLength>3)
		{
			slim_handle harray=slim_handle_alloc(sizeof(slim_float)*arrayLength);
			slim_float* array;
			if(!harray){
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_SetMemoryError(in_engine);
				slim_handle_unlock(hWebGLInstanceID);
				return;
				}
			array=(slim_float*)slim_handle_lock(harray);
			String_ToFloat32Array(message,name->fLength,array,arrayLength);
			glVertexAttrib4fv(indx,array);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
			checkError();
#endif
			slim_handle_unlock(hWebGLInstanceID);
			slim_handle_unlock(harray);
			slim_handle_free(harray);
		}
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
        TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(hWebGLInstanceID);
        return;
	}
        
    if (SLIM_DOM712_IF_Float32Array!= TDOMObj_GetInterface(engine_class, element_obj))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
    hinfo=TDOMObj_GetWebGLObjectValue(engine_class,element_obj);
    info=(WebGLArrayInfo*) slim_handle_lock(hinfo);
    array=(slim_byte*)slim_handle_lock(info->farray);
    glVertexAttrib4fv(indx,(slim_float*) (array+info->fbyteOffset));
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	slim_handle_unlock(info->farray);
    slim_handle_unlock(hinfo);
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "vertexAttrib4fv()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_vertexAttribPointer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int indx,size,type,stride,offset;
    slim_bool normalized;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
//	slim_int val;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_vertexAttribPointer);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method vertexAttribPointer()"));
    SLIM_DP(("DOM712_Method_vertexAttribPointer"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in unsigned long indx, in long size, in unsigned long type, in boolean normalized, in long stride, in long offset}, exceptions = {}
     */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_vertexAttribPointer->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "vertexAttribPointer()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &indx)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	
	if(indx<0 || indx>15)
	{
		slim_handle_unlock(hWebGLInstanceID);
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &size)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	normalized=TDOMArgs_ToBoolean(in_engine, in_argv, 3);

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &stride)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 5, &offset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		slim_handle_unlock(hWebGLInstanceID);
		return;
	}

	if(stride>255 || size<1 || size>4 ||stride<0 || offset<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if(!(type==WEBGL_BYTE || type==WEBGL_UNSIGNED_BYTE || type== WEBGL_SHORT || type== WEBGL_UNSIGNED_SHORT || type ==WEBGL_FLOAT))
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if(!iWebGLInstanceID->anybuffer)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		slim_handle_unlock(hWebGLInstanceID);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	switch(type)
	{
		case WEBGL_UNSIGNED_BYTE:
		case WEBGL_BYTE:
		{
			TWEBGLVertex* vertextab;
			
			vertextab=(TWEBGLVertex*)slim_handle_lock(iWebGLInstanceID->fvertexBufferPointer);
			vertextab[indx].fsize=size;
			vertextab[indx].ftypeSize=1;
			if(stride)
				vertextab[indx].fstride=stride;
			else
				vertextab[indx].fstride=vertextab[indx].fsize;
			if(iWebGLInstanceID->anybuffer & WEBGL_ARRAY_BUFFER_BINDED)
			{
				glVertexAttribPointer(indx,size,type,(char)normalized,stride,(slim_int*)offset);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
			}
			else
			{
				iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
			}
			vertextab[indx].foffset=offset;
			vertextab[indx].fbind=iWebGLInstanceID->fcurrentArrayBuffer;
			slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
		}
		break;
	case WEBGL_SHORT:
	case WEBGL_UNSIGNED_SHORT:
		if(stride%2 || offset%2)
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		else  
		{
			TWEBGLVertex* vertextab;
			vertextab=(TWEBGLVertex*)slim_handle_lock(iWebGLInstanceID->fvertexBufferPointer);
			vertextab[indx].fsize=size*2;
			vertextab[indx].ftypeSize=2;
			if(stride)
				vertextab[indx].fstride=stride;
			else
				vertextab[indx].fstride=vertextab[indx].fsize;
			
			vertextab[indx].foffset=offset;
			if(iWebGLInstanceID->anybuffer & WEBGL_ARRAY_BUFFER_BINDED)
			{
				glVertexAttribPointer(indx,size,type,(char)normalized,stride,(slim_int*)offset);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
			}
			else
			{
				iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
			}
			vertextab[indx].fbind=iWebGLInstanceID->fcurrentArrayBuffer;
			slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
		}
		break;
	case WEBGL_FLOAT:
		if(stride%4 || offset%4)
			webGLsetError(iWebGLInstanceID,WEBGL_INVALID_OPERATION);
		else
		{
			TWEBGLVertex* vertextab;
			
			vertextab=(TWEBGLVertex*)slim_handle_lock(iWebGLInstanceID->fvertexBufferPointer);
			vertextab[indx].fsize=size*4;
			vertextab[indx].ftypeSize=4;
			if(stride)
				vertextab[indx].fstride=stride;
			else
				vertextab[indx].fstride=vertextab[indx].fsize;
			
			vertextab[indx].foffset=offset;
			if(iWebGLInstanceID->anybuffer & WEBGL_ARRAY_BUFFER_BINDED)
			{
				glVertexAttribPointer(indx,size,type,(char)normalized,stride,(slim_int*)offset);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
				checkError();
#endif
			}
			else
			{
				iWebGLInstanceID->invalidOp=WEBGL_INVALID_OPERATION;
			}
			vertextab[indx].fbind=iWebGLInstanceID->fcurrentArrayBuffer;
			slim_handle_unlock(iWebGLInstanceID->fvertexBufferPointer);
		}
		break;
	}
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
        /* Ugh!: N/A */
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "vertexAttribPointer()");
        TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}


void
DOM712_Method_viewport(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
    slim_int x,y,width,height;
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_ENTER(DOM712_Method_viewport);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method viewport()"));
    SLIM_DP(("DOM712_Method_viewport"));
#endif
    /*
       WebGLRenderingContext     retval = void, args = {in long x, in long y, in long width, in long height}, exceptions = {}
     */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_viewport->fArgs) {
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "viewport()");
	}

#ifdef SLIM_CONFIG_USE_WEBGL
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &x)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &y)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &width)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &height)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
    hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	if(width<0 || height<0)
	{
		webGLsetError(iWebGLInstanceID,WEBGL_INVALID_VALUE);
		slim_handle_unlock(hWebGLInstanceID);			
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	SLIM_DP(("glViewport: %d,%d,%d,%d: %x", x,y,width,height,slimGetTickCountPeer()));
#endif
	WebGL_setWebGLInstanceCtxPeer(iWebGLInstanceID);
	glViewport(x,y,width,height);
#ifdef SLIM_CONFIG_DEBUG_WEBGL
	checkError();
#endif
	iWebGLInstanceID->fviewportSet=slim_true;
	slim_handle_unlock(hWebGLInstanceID);
    TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "viewport()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBGL */
}

void
DOM712_Method_compressedTexImage2D(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_compressedTexImage2D);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method compressedTexImage2D()"));
    SLIM_DP(("DOM712_Method_compressedTexImage2D"));
#endif
    /*
      WebGLRenderingContext     retval = void, args = {GLenum target,  GLint level,  GLenum internalformat, GLsizei width,  GLsizei height,  GLint border, ArrayBufferView data}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_compressedTexImage2D->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "compressedTexImage2D()");
    }
#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "compressedTexImage2D()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM712_Method_compressedTexSubImage2D(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_handle hWebGLInstanceID;
	TWEBGLinstanceID* iWebGLInstanceID;
#endif /* SLIM_CONFIG_USE_WEBGL */
#ifdef SLIM_CONFIG_DEBUG
    SLIM_ENTER(DOM712_Method_compressedTexSubImage2D);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method compressedTexSubImage2D()"));
    SLIM_DP(("DOM712_Method_compressedTexSubImage2D"));
#endif
    /*
      WebGLRenderingContext     retval = void, args = {GLenum target,  GLint level, GLint xoffset,  GLint yoffset, GLsizei width,  GLsizei height,  GLenum format, ArrayBufferView data}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM712M_compressedTexSubImage2D->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "compressedTexSubImage2D()");
    }
#ifdef SLIM_CONFIG_USE_WEBGL
	hWebGLInstanceID= TDOMObj_GetWebGLObjectValue(TScriptEngine_Class(in_engine),in_obj);
	iWebGLInstanceID = slim_handle_lock(hWebGLInstanceID);
	webGLsetError(iWebGLInstanceID,WEBGL_INVALID_ENUM);
	slim_handle_unlock(hWebGLInstanceID);
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "compressedTexSubImage2D()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}

SII_ROM jsbFNativeFunctionProc DOM712__method__compressedTexImage2D__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_ToNumberProgressive3,
		DOMUtil_ToNumberProgressive4,
		DOMUtil_ToNumberProgressive5,
		DOMUtil_JustPushProgressive6,
		jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__compressedTexSubImage2D__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_ToNumberProgressive3,
		DOMUtil_ToNumberProgressive4,
		DOMUtil_ToNumberProgressive5,
		DOMUtil_ToNumberProgressive6,
		DOMUtil_JustPushProgressive7,
		jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__activeTexture__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__attachShader__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		DOMUtil_ToStringProgressive1,
        DOMUtil_PushArgumentsForAttachShader,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__bindAttribLocation__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToStringProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__bindBuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToStringAndObjProgressive1_2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__bindFramebuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToStringAndObjProgressive1_2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__bindRenderbuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToStringAndObjProgressive1_2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__bindTexture__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToStringAndObjProgressive1_2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__blendColor__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__blendEquation__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__blendEquationSeparate__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__blendFunc__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__blendFuncSeparate__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__bufferData__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_JustPushProgressive1,
        DOMUtil_ToNumberProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__bufferSubData__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToStringAndObjProgressive2_3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__checkFramebufferStatus__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__clear__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__clearColor__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__clearDepth__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__clearStencil__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__colorMask__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToBooleanProgressive0,
        DOMUtil_ToBooleanProgressive1,
        DOMUtil_ToBooleanProgressive2,
        DOMUtil_ToBooleanProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__compileShader__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__copyTexImage2D__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        DOMUtil_ToNumberProgressive4,
        DOMUtil_ToNumberProgressive5,
        DOMUtil_ToNumberProgressive6,
        DOMUtil_ToNumberProgressive7,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__copyTexSubImage2D__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        DOMUtil_ToNumberProgressive4,
        DOMUtil_ToNumberProgressive5,
        DOMUtil_ToNumberProgressive6,
        DOMUtil_ToNumberProgressive7,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__createBuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__createFramebuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__createProgram__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__createRenderbuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__createShader__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__createTexture__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__cullFace__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__deleteBuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__deleteFramebuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__deleteProgram__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__deleteRenderbuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__deleteShader__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__deleteTexture__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__depthFunc__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__depthMask__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToBooleanProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__depthRange__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__detachShader__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
        DOMUtil_ToStringProgressive1,
		DOMUtil_PushArgumentsForAttachShader,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__disable__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__disableVertexAttribArray__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__drawArrays__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__drawElements__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__enable__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__enableVertexAttribArray__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__finish__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__flush__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__framebufferRenderbuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToStringAndObjProgressive3_4,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__framebufferTexture2D__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToStringAndObjProgressive3_5,
        DOMUtil_ToNumberProgressive4,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__frontFace__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__generateMipmap__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__get__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getActiveAttrib__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
        DOMUtil_ToNumberProgressive1,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getActiveUniform__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
        DOMUtil_ToNumberProgressive1,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getAttachedShaders__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getAttribLocation__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        DOMUtil_ToStringProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getBufferParameter__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getContextAttributes__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getError__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getExtension__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getFloat32__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToBooleanProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getFloat64__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToBooleanProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getFramebufferAttachmentParameter__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getInt16__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToBooleanProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getInt32__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToBooleanProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getInt8__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getParameter__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getProgramInfoLog__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getProgramParameter__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_2,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getRenderbufferParameter__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getShaderInfoLog__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_JustPushProgressive0,
        DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getShaderParameter__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_2,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getShaderSource__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_JustPushProgressive0,
        DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getSupportedExtensions__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getTexParameter__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getUint16__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToBooleanProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getUint32__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToBooleanProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getUint8__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getUniform__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_ToStringProgressive1,
        DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive1,
        DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getUniformLocation__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_2,
        DOMUtil_ToStringProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getVertexAttrib__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__getVertexAttribOffset__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__hint__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__initWebGLContextEvent__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
        DOMUtil_ToBooleanProgressive1,
        DOMUtil_ToBooleanProgressive2,
        DOMUtil_ToStringProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__isBuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__isContextLost__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__isEnabled__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__isFramebuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__isProgram__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__isRenderbuffer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__isShader__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__isTexture__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__lineWidth__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__linkProgram__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__pixelStorei__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__polygonOffset__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__readPixels__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        DOMUtil_ToNumberProgressive4,
        DOMUtil_ToNumberProgressive5,
        DOMUtil_JustPushProgressive6,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__renderbufferStorage__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__sampleCoverage__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToBooleanProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__scissor__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__set__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_2,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__setFloat32__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToBooleanProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__setFloat64__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToBooleanProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__setInt16__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_JustPushProgressive1,
        DOMUtil_ToBooleanProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__setInt32__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToBooleanProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__setInt8__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__setUint16__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_JustPushProgressive1,
        DOMUtil_ToBooleanProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__setUint32__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToBooleanProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__setUint8__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__shaderSource__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
        DOMUtil_ToStringProgressive1,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__stencilFunc__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__stencilFuncSeparate__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__stencilMask__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__stencilMaskSeparate__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__stencilOp__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__stencilOpSeparate__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__subarray__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__texImage2D__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        DOMUtil_ToNumberProgressive4,
        DOMUtil_JustPushProgressive5,
        DOMUtil_ToNumberProgressive6,
        DOMUtil_ToNumberProgressive7,
        DOMUtil_JustPushProgressive8,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__texParameterf__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__texParameteri__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__texSubImage2D__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        DOMUtil_ToNumberProgressive4,
        DOMUtil_ToNumberProgressive5,
        DOMUtil_JustPushProgressive6,
		DOMUtil_ToNumberProgressive7,
        DOMUtil_JustPushProgressive8,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__toString__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform1f__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform1fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_ToStringProgressive1,
        DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive1,
		DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform1i__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform1iv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_ToStringProgressive1,
        DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive1,
		DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform2f__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform2fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_ToStringProgressive1,
        DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive1,
		DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform2i__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform2iv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_ToStringProgressive1,
        DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive1,
		DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform3f__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform3fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_ToStringProgressive1,
        DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive1,
		DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform3i__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform3iv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_ToStringProgressive1,
        DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive1,
		DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform4f__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        DOMUtil_ToNumberProgressive4,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform4fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_ToStringProgressive1,
        DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive1,
		DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform4i__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_JustPushProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        DOMUtil_ToNumberProgressive4,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniform4iv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
		DOMUtil_ToStringProgressive1,
        DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive1,
		DOMUtil_JustPushProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniformMatrix2fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
        DOMUtil_ToBooleanProgressive1,
        DOMUtil_ToStringProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive2,
		DOMUtil_JustPushProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniformMatrix3fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringProgressive0,
        DOMUtil_ToBooleanProgressive1,
        DOMUtil_ToStringProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive2,
		DOMUtil_JustPushProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__uniformMatrix4fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
        DOMUtil_ToBooleanProgressive1,
        DOMUtil_ToStringProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive2,
		DOMUtil_JustPushProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__useProgram__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__validateProgram__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToStringAndObjProgressive0_1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__valueOf__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib1f__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib1fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToStringAndObjProgressive1_2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib2f__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib2fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToStringAndObjProgressive1_2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib3f__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib3fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToStringAndObjProgressive1_2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib4f__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        DOMUtil_ToNumberProgressive4,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib4fv__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToStringAndObjProgressive1_2,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttribPointer__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToBooleanProgressive3,
        DOMUtil_ToNumberProgressive4,
        DOMUtil_ToNumberProgressive5,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};

SII_ROM jsbFNativeFunctionProc DOM712__method__viewport__ProcArray[] = {
        jsbFBindObject_DOMMethodCommon_PrepareFrameData,
        DOMUtil_ToNumberProgressive0,
        DOMUtil_ToNumberProgressive1,
        DOMUtil_ToNumberProgressive2,
        DOMUtil_ToNumberProgressive3,
        jsbFBindObject_DOMMethodCommon_DOM712_Call,
};
#endif /* SLIM_CONFIG_LOOM */
#endif /* SLIM_CONFIG_LOOM */
#endif
