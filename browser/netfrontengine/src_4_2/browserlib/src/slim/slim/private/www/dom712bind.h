/*
	dom712bind.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOM712BIND_H_PRIVATE
#define SLIM_DOM712BIND_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#include <slim/private/www/dom712ifid.h>
#include <slim/private/token/dom712a.h>
#include <slim/private/token/dom712m.h>

void DOM712_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque);
void TDOMModuleEntry_DOM712_Init(TDOMModuleEntry *self);

/*             */
/* DOM binding */
/*             */
slim_bool DOM712_ROAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM712AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM712_ROAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM712AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM712_ROAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM712AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM712_ROAttr_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM712AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM712_RWAttr_boolean(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM712AttrInfo*, TDOMValue*, slim_bool);
void DOM712_Method_getUniformLocation(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bindTexture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_depthMask(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bufferData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getUniform(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib3fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_linkProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getSupportedExtensions(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bufferSubData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttribPointer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_polygonOffset(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_blendColor(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createTexture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_hint(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getUint32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getVertexAttrib(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_enableVertexAttribArray(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_depthRange(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_cullFace(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createFramebuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniformMatrix4fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_framebufferTexture2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteFramebuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_colorMask(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniformMatrix2fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getExtension(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getAttachedShaders(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_enable(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getUint16(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_blendEquation(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_texImage2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createBuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getUint8(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getInt8(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteTexture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_useProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib2fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_checkFramebufferStatus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_frontFace(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getBufferParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_texSubImage2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setInt32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_copyTexImage2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getVertexAttribOffset(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_disableVertexAttribArray(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_drawElements(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_blendFunc(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isFramebuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform3iv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_lineWidth(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getShaderInfoLog(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getTexParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getContextAttributes(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib1f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bindFramebuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setUint8(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isContextLost(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform1iv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getRenderbufferParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform2fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_get(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isTexture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getError(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_initWebGLContextEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_shaderSource(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteRenderbuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilMask(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bindBuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getAttribLocation(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform3i(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_blendEquationSeparate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_clear(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_blendFuncSeparate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setInt16(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilFuncSeparate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_readPixels(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_scissor(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform2i(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getActiveAttrib(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getShaderSource(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_generateMipmap(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bindAttribLocation(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform1fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform2iv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilOp(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib1fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform4fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setUint32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform4f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_flush(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isRenderbuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform1i(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setUint16(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getProgramParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getActiveUniform(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getFloat64(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilFunc(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_pixelStorei(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_set(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_disable(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib4fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createRenderbuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isBuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilOpSeparate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform4i(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getFramebufferAttachmentParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_sampleCoverage(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getInt16(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_depthFunc(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_texParameterf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib3f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_drawArrays(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_texParameteri(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib4f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getShaderParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_clearDepth(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_activeTexture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_viewport(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_detachShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setFloat64(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform1f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniformMatrix3fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteBuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_copyTexSubImage2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform3fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilMaskSeparate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_subarray(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_attachShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_compileShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getInt32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_clearColor(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_clearStencil(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_framebufferRenderbuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_finish(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform2f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setInt8(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_renderbufferStorage(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform3f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getProgramInfoLog(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_validateProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setFloat32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib2f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isEnabled(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getFloat32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bindRenderbuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform4iv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

SLIM_END_C_LINKAGE
#endif
