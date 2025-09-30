/*
	loom_dom712bind.h
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LOOM_DOM712BIND_H_PRIVATE
#define SLIM_LOOM_DOM712BIND_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM

SLIM_BEGIN_C_LINKAGE

#include <slim/private/www/dom712ifid.h>
#include <slim/private/token/dom712a.h>
#include <slim/private/token/dom712m.h>
#include <slim/private/token/loom_dom712c.h>
#include <slim/private/token/dom712i.h>
#include <jsb/jsbinding.h>

#ifdef SLIM_CONFIG_DOM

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
void DOM712_Method_activeTexture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_attachShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bindAttribLocation(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bindBuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bindFramebuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bindRenderbuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bindTexture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_blendColor(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_blendEquation(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_blendEquationSeparate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_blendFunc(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_blendFuncSeparate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bufferData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_bufferSubData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_checkFramebufferStatus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_clear(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_clearColor(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_clearDepth(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_clearStencil(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_colorMask(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_compileShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_compressedTexImage2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_compressedTexSubImage2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_copyTexImage2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_copyTexSubImage2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createBuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createFramebuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createRenderbuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_createTexture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_cullFace(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteBuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteFramebuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteRenderbuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_deleteTexture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_depthFunc(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_depthMask(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_depthRange(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_detachShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_disable(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_disableVertexAttribArray(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_drawArrays(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_drawElements(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_enable(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_enableVertexAttribArray(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_finish(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_flush(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_framebufferRenderbuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_framebufferTexture2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_frontFace(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_generateMipmap(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getActiveAttrib(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getActiveUniform(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getAttachedShaders(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getAttribLocation(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getBufferParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getContextAttributes(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getError(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getExtension(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getFloat32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getFloat64(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getFramebufferAttachmentParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getInt16(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getInt32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getInt8(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getProgramInfoLog(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getProgramParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getRenderbufferParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getShaderInfoLog(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getShaderParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getShaderSource(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getSupportedExtensions(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getTexParameter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getUint16(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getUint32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getUint8(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getUniform(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getUniformLocation(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getVertexAttrib(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_getVertexAttribOffset(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_hint(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_initWebGLContextEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isBuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isContextLost(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isEnabled(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isFramebuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isRenderbuffer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isShader(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_isTexture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_lineWidth(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_linkProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_pixelStorei(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_polygonOffset(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_readPixels(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_renderbufferStorage(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_sampleCoverage(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_scissor(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_set(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setFloat32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setFloat64(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setInt16(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setInt32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setInt8(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setUint16(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setUint32(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_setUint8(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_shaderSource(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilFunc(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilFuncSeparate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilMask(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilMaskSeparate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilOp(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_stencilOpSeparate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_subarray(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_texImage2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_texParameterf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_texParameteri(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_texSubImage2D(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform1f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform1fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform1i(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform1iv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform2f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform2fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform2i(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform2iv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform3f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform3fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform3i(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform3iv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform4f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform4fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform4i(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniform4iv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniformMatrix2fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniformMatrix3fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_uniformMatrix4fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_useProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_validateProgram(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib1f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib1fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib2f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib2fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib3f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib3fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib4f(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttrib4fv(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_vertexAttribPointer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM712_Method_viewport(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

extern SII_ROM jsbFNativeFunctionProc DOM712__method__activeTexture__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__attachShader__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__bindAttribLocation__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__bindBuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__bindFramebuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__bindRenderbuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__bindTexture__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__blendColor__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__blendEquation__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__blendEquationSeparate__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__blendFunc__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__blendFuncSeparate__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__bufferData__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__bufferSubData__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__checkFramebufferStatus__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__clear__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__clearColor__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__clearDepth__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__clearStencil__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__colorMask__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__compileShader__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__compressedTexImage2D__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__compressedTexSubImage2D__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__copyTexImage2D__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__copyTexSubImage2D__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__createBuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__createFramebuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__createProgram__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__createRenderbuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__createShader__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__createTexture__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__cullFace__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__deleteBuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__deleteFramebuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__deleteProgram__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__deleteRenderbuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__deleteShader__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__deleteTexture__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__depthFunc__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__depthMask__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__depthRange__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__detachShader__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__disable__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__disableVertexAttribArray__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__drawArrays__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__drawElements__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__enable__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__enableVertexAttribArray__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__finish__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__flush__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__framebufferRenderbuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__framebufferTexture2D__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__frontFace__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__generateMipmap__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getActiveAttrib__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getActiveUniform__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getAttachedShaders__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getAttribLocation__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getBufferParameter__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getContextAttributes__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getError__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getExtension__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getFloat32__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getFloat64__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getFramebufferAttachmentParameter__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getInt16__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getInt32__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getInt8__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getParameter__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getProgramInfoLog__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getProgramParameter__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getRenderbufferParameter__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getShaderInfoLog__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getShaderParameter__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getShaderSource__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getSupportedExtensions__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getTexParameter__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getUint16__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getUint32__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getUint8__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getUniform__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getUniformLocation__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getVertexAttrib__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__getVertexAttribOffset__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__hint__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__initWebGLContextEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__isBuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__isContextLost__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__isEnabled__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__isFramebuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__isProgram__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__isRenderbuffer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__isShader__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__isTexture__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__lineWidth__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__linkProgram__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__pixelStorei__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__polygonOffset__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__readPixels__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__renderbufferStorage__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__sampleCoverage__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__scissor__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__set__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__setFloat32__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__setFloat64__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__setInt16__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__setInt32__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__setInt8__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__setUint16__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__setUint32__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__setUint8__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__shaderSource__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__stencilFunc__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__stencilFuncSeparate__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__stencilMask__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__stencilMaskSeparate__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__stencilOp__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__stencilOpSeparate__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__subarray__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__texImage2D__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__texParameterf__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__texParameteri__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__texSubImage2D__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__toString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform1f__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform1fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform1i__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform1iv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform2f__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform2fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform2i__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform2iv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform3f__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform3fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform3i__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform3iv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform4f__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform4fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform4i__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniform4iv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniformMatrix2fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniformMatrix3fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__uniformMatrix4fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__useProgram__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__validateProgram__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__valueOf__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib1f__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib1fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib2f__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib2fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib3f__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib3fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib4f__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttrib4fv__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__vertexAttribPointer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM712__method__viewport__ProcArray[];

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_LOOM */
#endif /* SLIM_LOOM_DOM712BIND_H_PRIVATE */
