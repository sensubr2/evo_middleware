/*
	loom_dom712_method_resolve.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom712bind.h>


#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_DOM712IFName[] =
{
	SLIM_T("ArrayBuffer"),
	SLIM_T("ArrayBufferView"),
	SLIM_T("Int8Array"),
	SLIM_T("Uint8Array"),
	SLIM_T("Int16Array"),
	SLIM_T("Uint16Array"),
	SLIM_T("Int32Array"),
	SLIM_T("Uint32Array"),
	SLIM_T("WebGLFloatArray"),
	SLIM_T("Float32Array"),
	SLIM_T("Float64Array"),
	SLIM_T("DataView"),
	SLIM_T("WebGLContextAttributes"),
	SLIM_T("WebGLObject"),
	SLIM_T("WebGLBuffer"),
	SLIM_T("WebGLFramebuffer"),
	SLIM_T("WebGLProgram"),
	SLIM_T("WebGLRenderbuffer"),
	SLIM_T("WebGLShader"),
	SLIM_T("WebGLTexture"),
	SLIM_T("WebGLUniformLocation"),
	SLIM_T("WebGLActiveInfo"),
	SLIM_T("WebGLRenderingContext"),
	SLIM_T("WebGLContextEvent"),
};

SLIM_PRIVATE SLIM_ROM TDOMMethodProcInfo cSlim_DOM712Method_Proc[SLIM_TOKEN_DOM712M_TOKENS] =
{
	{SLIM_TKNAM_DOM712M_activeTexture, DOM712_Method_activeTexture, 1, DOM712_MethodPreCheck, DOM712__method__activeTexture__ProcArray, sii_nil},	/* activeTexture */
	{SLIM_TKNAM_DOM712M_attachShader, DOM712_Method_attachShader, 2, DOM712_MethodPreCheck, DOM712__method__attachShader__ProcArray, sii_nil},	/* attachShader */
	{SLIM_TKNAM_DOM712M_bindAttribLocation, DOM712_Method_bindAttribLocation, 3, DOM712_MethodPreCheck, DOM712__method__bindAttribLocation__ProcArray, sii_nil},	/* bindAttribLocation */
	{SLIM_TKNAM_DOM712M_bindBuffer, DOM712_Method_bindBuffer, 2, DOM712_MethodPreCheck, DOM712__method__bindBuffer__ProcArray, sii_nil},	/* bindBuffer */
	{SLIM_TKNAM_DOM712M_bindFramebuffer, DOM712_Method_bindFramebuffer, 2, DOM712_MethodPreCheck, DOM712__method__bindFramebuffer__ProcArray, sii_nil},	/* bindFramebuffer */
	{SLIM_TKNAM_DOM712M_bindRenderbuffer, DOM712_Method_bindRenderbuffer, 2, DOM712_MethodPreCheck, DOM712__method__bindRenderbuffer__ProcArray, sii_nil},	/* bindRenderbuffer */
	{SLIM_TKNAM_DOM712M_bindTexture, DOM712_Method_bindTexture, 2, DOM712_MethodPreCheck, DOM712__method__bindTexture__ProcArray, sii_nil},	/* bindTexture */
	{SLIM_TKNAM_DOM712M_blendColor, DOM712_Method_blendColor, 4, DOM712_MethodPreCheck, DOM712__method__blendColor__ProcArray, sii_nil},	/* blendColor */
	{SLIM_TKNAM_DOM712M_blendEquation, DOM712_Method_blendEquation, 1, DOM712_MethodPreCheck, DOM712__method__blendEquation__ProcArray, sii_nil},	/* blendEquation */
	{SLIM_TKNAM_DOM712M_blendEquationSeparate, DOM712_Method_blendEquationSeparate, 2, DOM712_MethodPreCheck, DOM712__method__blendEquationSeparate__ProcArray, sii_nil},	/* blendEquationSeparate */
	{SLIM_TKNAM_DOM712M_blendFunc, DOM712_Method_blendFunc, 2, DOM712_MethodPreCheck, DOM712__method__blendFunc__ProcArray, sii_nil},	/* blendFunc */
	{SLIM_TKNAM_DOM712M_blendFuncSeparate, DOM712_Method_blendFuncSeparate, 4, DOM712_MethodPreCheck, DOM712__method__blendFuncSeparate__ProcArray, sii_nil},	/* blendFuncSeparate */
	{SLIM_TKNAM_DOM712M_bufferData, DOM712_Method_bufferData, 3, DOM712_MethodPreCheck, DOM712__method__bufferData__ProcArray, sii_nil},	/* bufferData */
	{SLIM_TKNAM_DOM712M_bufferSubData, DOM712_Method_bufferSubData, 3, DOM712_MethodPreCheck, DOM712__method__bufferSubData__ProcArray, sii_nil},	/* bufferSubData */
	{SLIM_TKNAM_DOM712M_checkFramebufferStatus, DOM712_Method_checkFramebufferStatus, 1, DOM712_MethodPreCheck, DOM712__method__checkFramebufferStatus__ProcArray, sii_nil},	/* checkFramebufferStatus */
	{SLIM_TKNAM_DOM712M_clear, DOM712_Method_clear, 1, DOM712_MethodPreCheck, DOM712__method__clear__ProcArray, sii_nil},	/* clear */
	{SLIM_TKNAM_DOM712M_clearColor, DOM712_Method_clearColor, 4, DOM712_MethodPreCheck, DOM712__method__clearColor__ProcArray, sii_nil},	/* clearColor */
	{SLIM_TKNAM_DOM712M_clearDepth, DOM712_Method_clearDepth, 1, DOM712_MethodPreCheck, DOM712__method__clearDepth__ProcArray, sii_nil},	/* clearDepth */
	{SLIM_TKNAM_DOM712M_clearStencil, DOM712_Method_clearStencil, 1, DOM712_MethodPreCheck, DOM712__method__clearStencil__ProcArray, sii_nil},	/* clearStencil */
	{SLIM_TKNAM_DOM712M_colorMask, DOM712_Method_colorMask, 4, DOM712_MethodPreCheck, DOM712__method__colorMask__ProcArray, sii_nil},	/* colorMask */
	{SLIM_TKNAM_DOM712M_compileShader, DOM712_Method_compileShader, 1, DOM712_MethodPreCheck, DOM712__method__compileShader__ProcArray, sii_nil},	/* compileShader */
	{SLIM_TKNAM_DOM712M_compressedTexImage2D, DOM712_Method_compressedTexImage2D, 7, DOM712_MethodPreCheck, DOM712__method__compressedTexImage2D__ProcArray, sii_nil},	/* compressedTexImage2D */
	{SLIM_TKNAM_DOM712M_compressedTexSubImage2D, DOM712_Method_compressedTexSubImage2D, 8, DOM712_MethodPreCheck, DOM712__method__compressedTexSubImage2D__ProcArray, sii_nil},	/* compressedTexSubImage2D */
	{SLIM_TKNAM_DOM712M_copyTexImage2D, DOM712_Method_copyTexImage2D, 8, DOM712_MethodPreCheck, DOM712__method__copyTexImage2D__ProcArray, sii_nil},	/* copyTexImage2D */
	{SLIM_TKNAM_DOM712M_copyTexSubImage2D, DOM712_Method_copyTexSubImage2D, 8, DOM712_MethodPreCheck, DOM712__method__copyTexSubImage2D__ProcArray, sii_nil},	/* copyTexSubImage2D */
	{SLIM_TKNAM_DOM712M_createBuffer, DOM712_Method_createBuffer, 0, DOM712_MethodPreCheck, DOM712__method__createBuffer__ProcArray, sii_nil},	/* createBuffer */
	{SLIM_TKNAM_DOM712M_createFramebuffer, DOM712_Method_createFramebuffer, 0, DOM712_MethodPreCheck, DOM712__method__createFramebuffer__ProcArray, sii_nil},	/* createFramebuffer */
	{SLIM_TKNAM_DOM712M_createProgram, DOM712_Method_createProgram, 0, DOM712_MethodPreCheck, DOM712__method__createProgram__ProcArray, sii_nil},	/* createProgram */
	{SLIM_TKNAM_DOM712M_createRenderbuffer, DOM712_Method_createRenderbuffer, 0, DOM712_MethodPreCheck, DOM712__method__createRenderbuffer__ProcArray, sii_nil},	/* createRenderbuffer */
	{SLIM_TKNAM_DOM712M_createShader, DOM712_Method_createShader, 1, DOM712_MethodPreCheck, DOM712__method__createShader__ProcArray, sii_nil},	/* createShader */
	{SLIM_TKNAM_DOM712M_createTexture, DOM712_Method_createTexture, 0, DOM712_MethodPreCheck, DOM712__method__createTexture__ProcArray, sii_nil},	/* createTexture */
	{SLIM_TKNAM_DOM712M_cullFace, DOM712_Method_cullFace, 1, DOM712_MethodPreCheck, DOM712__method__cullFace__ProcArray, sii_nil},	/* cullFace */
	{SLIM_TKNAM_DOM712M_deleteBuffer, DOM712_Method_deleteBuffer, 1, DOM712_MethodPreCheck, DOM712__method__deleteBuffer__ProcArray, sii_nil},	/* deleteBuffer */
	{SLIM_TKNAM_DOM712M_deleteFramebuffer, DOM712_Method_deleteFramebuffer, 1, DOM712_MethodPreCheck, DOM712__method__deleteFramebuffer__ProcArray, sii_nil},	/* deleteFramebuffer */
	{SLIM_TKNAM_DOM712M_deleteProgram, DOM712_Method_deleteProgram, 1, DOM712_MethodPreCheck, DOM712__method__deleteProgram__ProcArray, sii_nil},	/* deleteProgram */
	{SLIM_TKNAM_DOM712M_deleteRenderbuffer, DOM712_Method_deleteRenderbuffer, 1, DOM712_MethodPreCheck, DOM712__method__deleteRenderbuffer__ProcArray, sii_nil},	/* deleteRenderbuffer */
	{SLIM_TKNAM_DOM712M_deleteShader, DOM712_Method_deleteShader, 1, DOM712_MethodPreCheck, DOM712__method__deleteShader__ProcArray, sii_nil},	/* deleteShader */
	{SLIM_TKNAM_DOM712M_deleteTexture, DOM712_Method_deleteTexture, 1, DOM712_MethodPreCheck, DOM712__method__deleteTexture__ProcArray, sii_nil},	/* deleteTexture */
	{SLIM_TKNAM_DOM712M_depthFunc, DOM712_Method_depthFunc, 1, DOM712_MethodPreCheck, DOM712__method__depthFunc__ProcArray, sii_nil},	/* depthFunc */
	{SLIM_TKNAM_DOM712M_depthMask, DOM712_Method_depthMask, 1, DOM712_MethodPreCheck, DOM712__method__depthMask__ProcArray, sii_nil},	/* depthMask */
	{SLIM_TKNAM_DOM712M_depthRange, DOM712_Method_depthRange, 2, DOM712_MethodPreCheck, DOM712__method__depthRange__ProcArray, sii_nil},	/* depthRange */
	{SLIM_TKNAM_DOM712M_detachShader, DOM712_Method_detachShader, 2, DOM712_MethodPreCheck, DOM712__method__detachShader__ProcArray, sii_nil},	/* detachShader */
	{SLIM_TKNAM_DOM712M_disable, DOM712_Method_disable, 1, DOM712_MethodPreCheck, DOM712__method__disable__ProcArray, sii_nil},	/* disable */
	{SLIM_TKNAM_DOM712M_disableVertexAttribArray, DOM712_Method_disableVertexAttribArray, 1, DOM712_MethodPreCheck, DOM712__method__disableVertexAttribArray__ProcArray, sii_nil},	/* disableVertexAttribArray */
	{SLIM_TKNAM_DOM712M_drawArrays, DOM712_Method_drawArrays, 3, DOM712_MethodPreCheck, DOM712__method__drawArrays__ProcArray, sii_nil},	/* drawArrays */
	{SLIM_TKNAM_DOM712M_drawElements, DOM712_Method_drawElements, 4, DOM712_MethodPreCheck, DOM712__method__drawElements__ProcArray, sii_nil},	/* drawElements */
	{SLIM_TKNAM_DOM712M_enable, DOM712_Method_enable, 1, DOM712_MethodPreCheck, DOM712__method__enable__ProcArray, sii_nil},	/* enable */
	{SLIM_TKNAM_DOM712M_enableVertexAttribArray, DOM712_Method_enableVertexAttribArray, 1, DOM712_MethodPreCheck, DOM712__method__enableVertexAttribArray__ProcArray, sii_nil},	/* enableVertexAttribArray */
	{SLIM_TKNAM_DOM712M_finish, DOM712_Method_finish, 0, DOM712_MethodPreCheck, DOM712__method__finish__ProcArray, sii_nil},	/* finish */
	{SLIM_TKNAM_DOM712M_flush, DOM712_Method_flush, 0, DOM712_MethodPreCheck, DOM712__method__flush__ProcArray, sii_nil},	/* flush */
	{SLIM_TKNAM_DOM712M_framebufferRenderbuffer, DOM712_Method_framebufferRenderbuffer, 4, DOM712_MethodPreCheck, DOM712__method__framebufferRenderbuffer__ProcArray, sii_nil},	/* framebufferRenderbuffer */
	{SLIM_TKNAM_DOM712M_framebufferTexture2D, DOM712_Method_framebufferTexture2D, 5, DOM712_MethodPreCheck, DOM712__method__framebufferTexture2D__ProcArray, sii_nil},	/* framebufferTexture2D */
	{SLIM_TKNAM_DOM712M_frontFace, DOM712_Method_frontFace, 1, DOM712_MethodPreCheck, DOM712__method__frontFace__ProcArray, sii_nil},	/* frontFace */
	{SLIM_TKNAM_DOM712M_generateMipmap, DOM712_Method_generateMipmap, 1, DOM712_MethodPreCheck, DOM712__method__generateMipmap__ProcArray, sii_nil},	/* generateMipmap */
	{SLIM_TKNAM_DOM712M_getActiveAttrib, DOM712_Method_getActiveAttrib, 2, DOM712_MethodPreCheck, DOM712__method__getActiveAttrib__ProcArray, sii_nil},	/* getActiveAttrib */
	{SLIM_TKNAM_DOM712M_getActiveUniform, DOM712_Method_getActiveUniform, 2, DOM712_MethodPreCheck, DOM712__method__getActiveUniform__ProcArray, sii_nil},	/* getActiveUniform */
	{SLIM_TKNAM_DOM712M_getAttachedShaders, DOM712_Method_getAttachedShaders, 1, DOM712_MethodPreCheck, DOM712__method__getAttachedShaders__ProcArray, sii_nil},	/* getAttachedShaders */
	{SLIM_TKNAM_DOM712M_getAttribLocation, DOM712_Method_getAttribLocation, 2, DOM712_MethodPreCheck, DOM712__method__getAttribLocation__ProcArray, sii_nil},	/* getAttribLocation */
	{SLIM_TKNAM_DOM712M_getBufferParameter, DOM712_Method_getBufferParameter, 2, DOM712_MethodPreCheck, DOM712__method__getBufferParameter__ProcArray, sii_nil},	/* getBufferParameter */
	{SLIM_TKNAM_DOM712M_getContextAttributes, DOM712_Method_getContextAttributes, 0, DOM712_MethodPreCheck, DOM712__method__getContextAttributes__ProcArray, sii_nil},	/* getContextAttributes */
	{SLIM_TKNAM_DOM712M_getError, DOM712_Method_getError, 0, DOM712_MethodPreCheck, DOM712__method__getError__ProcArray, sii_nil},	/* getError */
	{SLIM_TKNAM_DOM712M_getExtension, DOM712_Method_getExtension, 1, DOM712_MethodPreCheck, DOM712__method__getExtension__ProcArray, sii_nil},	/* getExtension */
	{SLIM_TKNAM_DOM712M_getFloat32, DOM712_Method_getFloat32, 2, DOM712_MethodPreCheck, DOM712__method__getFloat32__ProcArray, sii_nil},	/* getFloat32 */
	{SLIM_TKNAM_DOM712M_getFloat64, DOM712_Method_getFloat64, 2, DOM712_MethodPreCheck, DOM712__method__getFloat64__ProcArray, sii_nil},	/* getFloat64 */
	{SLIM_TKNAM_DOM712M_getFramebufferAttachmentParameter, DOM712_Method_getFramebufferAttachmentParameter, 3, DOM712_MethodPreCheck, DOM712__method__getFramebufferAttachmentParameter__ProcArray, sii_nil},	/* getFramebufferAttachmentParameter */
	{SLIM_TKNAM_DOM712M_getInt16, DOM712_Method_getInt16, 2, DOM712_MethodPreCheck, DOM712__method__getInt16__ProcArray, sii_nil},	/* getInt16 */
	{SLIM_TKNAM_DOM712M_getInt32, DOM712_Method_getInt32, 2, DOM712_MethodPreCheck, DOM712__method__getInt32__ProcArray, sii_nil},	/* getInt32 */
	{SLIM_TKNAM_DOM712M_getInt8, DOM712_Method_getInt8, 1, DOM712_MethodPreCheck, DOM712__method__getInt8__ProcArray, sii_nil},	/* getInt8 */
	{SLIM_TKNAM_DOM712M_getParameter, DOM712_Method_getParameter, 1, DOM712_MethodPreCheck, DOM712__method__getParameter__ProcArray, sii_nil},	/* getParameter */
	{SLIM_TKNAM_DOM712M_getProgramInfoLog, DOM712_Method_getProgramInfoLog, 1, DOM712_MethodPreCheck, DOM712__method__getProgramInfoLog__ProcArray, sii_nil},	/* getProgramInfoLog */
	{SLIM_TKNAM_DOM712M_getProgramParameter, DOM712_Method_getProgramParameter, 2, DOM712_MethodPreCheck, DOM712__method__getProgramParameter__ProcArray, sii_nil},	/* getProgramParameter */
	{SLIM_TKNAM_DOM712M_getRenderbufferParameter, DOM712_Method_getRenderbufferParameter, 2, DOM712_MethodPreCheck, DOM712__method__getRenderbufferParameter__ProcArray, sii_nil},	/* getRenderbufferParameter */
	{SLIM_TKNAM_DOM712M_getShaderInfoLog, DOM712_Method_getShaderInfoLog, 1, DOM712_MethodPreCheck, DOM712__method__getShaderInfoLog__ProcArray, sii_nil},	/* getShaderInfoLog */
	{SLIM_TKNAM_DOM712M_getShaderParameter, DOM712_Method_getShaderParameter, 2, DOM712_MethodPreCheck, DOM712__method__getShaderParameter__ProcArray, sii_nil},	/* getShaderParameter */
	{SLIM_TKNAM_DOM712M_getShaderSource, DOM712_Method_getShaderSource, 1, DOM712_MethodPreCheck, DOM712__method__getShaderSource__ProcArray, sii_nil},	/* getShaderSource */
	{SLIM_TKNAM_DOM712M_getSupportedExtensions, DOM712_Method_getSupportedExtensions, 0, DOM712_MethodPreCheck, DOM712__method__getSupportedExtensions__ProcArray, sii_nil},	/* getSupportedExtensions */
	{SLIM_TKNAM_DOM712M_getTexParameter, DOM712_Method_getTexParameter, 2, DOM712_MethodPreCheck, DOM712__method__getTexParameter__ProcArray, sii_nil},	/* getTexParameter */
	{SLIM_TKNAM_DOM712M_getUint16, DOM712_Method_getUint16, 2, DOM712_MethodPreCheck, DOM712__method__getUint16__ProcArray, sii_nil},	/* getUint16 */
	{SLIM_TKNAM_DOM712M_getUint32, DOM712_Method_getUint32, 2, DOM712_MethodPreCheck, DOM712__method__getUint32__ProcArray, sii_nil},	/* getUint32 */
	{SLIM_TKNAM_DOM712M_getUint8, DOM712_Method_getUint8, 1, DOM712_MethodPreCheck, DOM712__method__getUint8__ProcArray, sii_nil},	/* getUint8 */
	{SLIM_TKNAM_DOM712M_getUniform, DOM712_Method_getUniform, 2, DOM712_MethodPreCheck, DOM712__method__getUniform__ProcArray, sii_nil},	/* getUniform */
	{SLIM_TKNAM_DOM712M_getUniformLocation, DOM712_Method_getUniformLocation, 2, DOM712_MethodPreCheck, DOM712__method__getUniformLocation__ProcArray, sii_nil},	/* getUniformLocation */
	{SLIM_TKNAM_DOM712M_getVertexAttrib, DOM712_Method_getVertexAttrib, 2, DOM712_MethodPreCheck, DOM712__method__getVertexAttrib__ProcArray, sii_nil},	/* getVertexAttrib */
	{SLIM_TKNAM_DOM712M_getVertexAttribOffset, DOM712_Method_getVertexAttribOffset, 2, DOM712_MethodPreCheck, DOM712__method__getVertexAttribOffset__ProcArray, sii_nil},	/* getVertexAttribOffset */
	{SLIM_TKNAM_DOM712M_hint, DOM712_Method_hint, 2, DOM712_MethodPreCheck, DOM712__method__hint__ProcArray, sii_nil},	/* hint */
	{SLIM_TKNAM_DOM712M_initWebGLContextEvent, DOM712_Method_initWebGLContextEvent, 4, DOM712_MethodPreCheck, DOM712__method__initWebGLContextEvent__ProcArray, sii_nil},	/* initWebGLContextEvent */
	{SLIM_TKNAM_DOM712M_isBuffer, DOM712_Method_isBuffer, 1, DOM712_MethodPreCheck, DOM712__method__isBuffer__ProcArray, sii_nil},	/* isBuffer */
	{SLIM_TKNAM_DOM712M_isContextLost, DOM712_Method_isContextLost, 0, DOM712_MethodPreCheck, DOM712__method__isContextLost__ProcArray, sii_nil},	/* isContextLost */
	{SLIM_TKNAM_DOM712M_isEnabled, DOM712_Method_isEnabled, 1, DOM712_MethodPreCheck, DOM712__method__isEnabled__ProcArray, sii_nil},	/* isEnabled */
	{SLIM_TKNAM_DOM712M_isFramebuffer, DOM712_Method_isFramebuffer, 1, DOM712_MethodPreCheck, DOM712__method__isFramebuffer__ProcArray, sii_nil},	/* isFramebuffer */
	{SLIM_TKNAM_DOM712M_isProgram, DOM712_Method_isProgram, 1, DOM712_MethodPreCheck, DOM712__method__isProgram__ProcArray, sii_nil},	/* isProgram */
	{SLIM_TKNAM_DOM712M_isRenderbuffer, DOM712_Method_isRenderbuffer, 1, DOM712_MethodPreCheck, DOM712__method__isRenderbuffer__ProcArray, sii_nil},	/* isRenderbuffer */
	{SLIM_TKNAM_DOM712M_isShader, DOM712_Method_isShader, 1, DOM712_MethodPreCheck, DOM712__method__isShader__ProcArray, sii_nil},	/* isShader */
	{SLIM_TKNAM_DOM712M_isTexture, DOM712_Method_isTexture, 1, DOM712_MethodPreCheck, DOM712__method__isTexture__ProcArray, sii_nil},	/* isTexture */
	{SLIM_TKNAM_DOM712M_lineWidth, DOM712_Method_lineWidth, 1, DOM712_MethodPreCheck, DOM712__method__lineWidth__ProcArray, sii_nil},	/* lineWidth */
	{SLIM_TKNAM_DOM712M_linkProgram, DOM712_Method_linkProgram, 1, DOM712_MethodPreCheck, DOM712__method__linkProgram__ProcArray, sii_nil},	/* linkProgram */
	{SLIM_TKNAM_DOM712M_pixelStorei, DOM712_Method_pixelStorei, 2, DOM712_MethodPreCheck, DOM712__method__pixelStorei__ProcArray, sii_nil},	/* pixelStorei */
	{SLIM_TKNAM_DOM712M_polygonOffset, DOM712_Method_polygonOffset, 2, DOM712_MethodPreCheck, DOM712__method__polygonOffset__ProcArray, sii_nil},	/* polygonOffset */
	{SLIM_TKNAM_DOM712M_readPixels, DOM712_Method_readPixels, 7, DOM712_MethodPreCheck, DOM712__method__readPixels__ProcArray, sii_nil},	/* readPixels */
	{SLIM_TKNAM_DOM712M_renderbufferStorage, DOM712_Method_renderbufferStorage, 4, DOM712_MethodPreCheck, DOM712__method__renderbufferStorage__ProcArray, sii_nil},	/* renderbufferStorage */
	{SLIM_TKNAM_DOM712M_sampleCoverage, DOM712_Method_sampleCoverage, 2, DOM712_MethodPreCheck, DOM712__method__sampleCoverage__ProcArray, sii_nil},	/* sampleCoverage */
	{SLIM_TKNAM_DOM712M_scissor, DOM712_Method_scissor, 4, DOM712_MethodPreCheck, DOM712__method__scissor__ProcArray, sii_nil},	/* scissor */
	{SLIM_TKNAM_DOM712M_set, DOM712_Method_set, 1, DOM712_MethodPreCheck, DOM712__method__set__ProcArray, sii_nil},	/* set */
	{SLIM_TKNAM_DOM712M_setFloat32, DOM712_Method_setFloat32, 3, DOM712_MethodPreCheck, DOM712__method__setFloat32__ProcArray, sii_nil},	/* setFloat32 */
	{SLIM_TKNAM_DOM712M_setFloat64, DOM712_Method_setFloat64, 3, DOM712_MethodPreCheck, DOM712__method__setFloat64__ProcArray, sii_nil},	/* setFloat64 */
	{SLIM_TKNAM_DOM712M_setInt16, DOM712_Method_setInt16, 3, DOM712_MethodPreCheck, DOM712__method__setInt16__ProcArray, sii_nil},	/* setInt16 */
	{SLIM_TKNAM_DOM712M_setInt32, DOM712_Method_setInt32, 3, DOM712_MethodPreCheck, DOM712__method__setInt32__ProcArray, sii_nil},	/* setInt32 */
	{SLIM_TKNAM_DOM712M_setInt8, DOM712_Method_setInt8, 2, DOM712_MethodPreCheck, DOM712__method__setInt8__ProcArray, sii_nil},	/* setInt8 */
	{SLIM_TKNAM_DOM712M_setUint16, DOM712_Method_setUint16, 3, DOM712_MethodPreCheck, DOM712__method__setUint16__ProcArray, sii_nil},	/* setUint16 */
	{SLIM_TKNAM_DOM712M_setUint32, DOM712_Method_setUint32, 3, DOM712_MethodPreCheck, DOM712__method__setUint32__ProcArray, sii_nil},	/* setUint32 */
	{SLIM_TKNAM_DOM712M_setUint8, DOM712_Method_setUint8, 2, DOM712_MethodPreCheck, DOM712__method__setUint8__ProcArray, sii_nil},	/* setUint8 */
	{SLIM_TKNAM_DOM712M_shaderSource, DOM712_Method_shaderSource, 2, DOM712_MethodPreCheck, DOM712__method__shaderSource__ProcArray, sii_nil},	/* shaderSource */
	{SLIM_TKNAM_DOM712M_stencilFunc, DOM712_Method_stencilFunc, 3, DOM712_MethodPreCheck, DOM712__method__stencilFunc__ProcArray, sii_nil},	/* stencilFunc */
	{SLIM_TKNAM_DOM712M_stencilFuncSeparate, DOM712_Method_stencilFuncSeparate, 4, DOM712_MethodPreCheck, DOM712__method__stencilFuncSeparate__ProcArray, sii_nil},	/* stencilFuncSeparate */
	{SLIM_TKNAM_DOM712M_stencilMask, DOM712_Method_stencilMask, 1, DOM712_MethodPreCheck, DOM712__method__stencilMask__ProcArray, sii_nil},	/* stencilMask */
	{SLIM_TKNAM_DOM712M_stencilMaskSeparate, DOM712_Method_stencilMaskSeparate, 2, DOM712_MethodPreCheck, DOM712__method__stencilMaskSeparate__ProcArray, sii_nil},	/* stencilMaskSeparate */
	{SLIM_TKNAM_DOM712M_stencilOp, DOM712_Method_stencilOp, 3, DOM712_MethodPreCheck, DOM712__method__stencilOp__ProcArray, sii_nil},	/* stencilOp */
	{SLIM_TKNAM_DOM712M_stencilOpSeparate, DOM712_Method_stencilOpSeparate, 4, DOM712_MethodPreCheck, DOM712__method__stencilOpSeparate__ProcArray, sii_nil},	/* stencilOpSeparate */
	{SLIM_TKNAM_DOM712M_subarray, DOM712_Method_subarray, 2, DOM712_MethodPreCheck, DOM712__method__subarray__ProcArray, sii_nil},	/* subarray */
	{SLIM_TKNAM_DOM712M_texImage2D, DOM712_Method_texImage2D, 6, DOM712_MethodPreCheck, DOM712__method__texImage2D__ProcArray, sii_nil},	/* texImage2D */
	{SLIM_TKNAM_DOM712M_texParameterf, DOM712_Method_texParameterf, 3, DOM712_MethodPreCheck, DOM712__method__texParameterf__ProcArray, sii_nil},	/* texParameterf */
	{SLIM_TKNAM_DOM712M_texParameteri, DOM712_Method_texParameteri, 3, DOM712_MethodPreCheck, DOM712__method__texParameteri__ProcArray, sii_nil},	/* texParameteri */
	{SLIM_TKNAM_DOM712M_texSubImage2D, DOM712_Method_texSubImage2D, 7, DOM712_MethodPreCheck, DOM712__method__texSubImage2D__ProcArray, sii_nil},	/* texSubImage2D */
	{SLIM_TKNAM_DOM712M_toString, DOM712_Method_toString, 0, DOM712_MethodPreCheck, DOM712__method__toString__ProcArray, sii_nil},	/* toString */
	{SLIM_TKNAM_DOM712M_uniform1f, DOM712_Method_uniform1f, 2, DOM712_MethodPreCheck, DOM712__method__uniform1f__ProcArray, sii_nil},	/* uniform1f */
	{SLIM_TKNAM_DOM712M_uniform1fv, DOM712_Method_uniform1fv, 2, DOM712_MethodPreCheck, DOM712__method__uniform1fv__ProcArray, sii_nil},	/* uniform1fv */
	{SLIM_TKNAM_DOM712M_uniform1i, DOM712_Method_uniform1i, 2, DOM712_MethodPreCheck, DOM712__method__uniform1i__ProcArray, sii_nil},	/* uniform1i */
	{SLIM_TKNAM_DOM712M_uniform1iv, DOM712_Method_uniform1iv, 2, DOM712_MethodPreCheck, DOM712__method__uniform1iv__ProcArray, sii_nil},	/* uniform1iv */
	{SLIM_TKNAM_DOM712M_uniform2f, DOM712_Method_uniform2f, 3, DOM712_MethodPreCheck, DOM712__method__uniform2f__ProcArray, sii_nil},	/* uniform2f */
	{SLIM_TKNAM_DOM712M_uniform2fv, DOM712_Method_uniform2fv, 2, DOM712_MethodPreCheck, DOM712__method__uniform2fv__ProcArray, sii_nil},	/* uniform2fv */
	{SLIM_TKNAM_DOM712M_uniform2i, DOM712_Method_uniform2i, 3, DOM712_MethodPreCheck, DOM712__method__uniform2i__ProcArray, sii_nil},	/* uniform2i */
	{SLIM_TKNAM_DOM712M_uniform2iv, DOM712_Method_uniform2iv, 2, DOM712_MethodPreCheck, DOM712__method__uniform2iv__ProcArray, sii_nil},	/* uniform2iv */
	{SLIM_TKNAM_DOM712M_uniform3f, DOM712_Method_uniform3f, 4, DOM712_MethodPreCheck, DOM712__method__uniform3f__ProcArray, sii_nil},	/* uniform3f */
	{SLIM_TKNAM_DOM712M_uniform3fv, DOM712_Method_uniform3fv, 2, DOM712_MethodPreCheck, DOM712__method__uniform3fv__ProcArray, sii_nil},	/* uniform3fv */
	{SLIM_TKNAM_DOM712M_uniform3i, DOM712_Method_uniform3i, 4, DOM712_MethodPreCheck, DOM712__method__uniform3i__ProcArray, sii_nil},	/* uniform3i */
	{SLIM_TKNAM_DOM712M_uniform3iv, DOM712_Method_uniform3iv, 2, DOM712_MethodPreCheck, DOM712__method__uniform3iv__ProcArray, sii_nil},	/* uniform3iv */
	{SLIM_TKNAM_DOM712M_uniform4f, DOM712_Method_uniform4f, 5, DOM712_MethodPreCheck, DOM712__method__uniform4f__ProcArray, sii_nil},	/* uniform4f */
	{SLIM_TKNAM_DOM712M_uniform4fv, DOM712_Method_uniform4fv, 2, DOM712_MethodPreCheck, DOM712__method__uniform4fv__ProcArray, sii_nil},	/* uniform4fv */
	{SLIM_TKNAM_DOM712M_uniform4i, DOM712_Method_uniform4i, 5, DOM712_MethodPreCheck, DOM712__method__uniform4i__ProcArray, sii_nil},	/* uniform4i */
	{SLIM_TKNAM_DOM712M_uniform4iv, DOM712_Method_uniform4iv, 2, DOM712_MethodPreCheck, DOM712__method__uniform4iv__ProcArray, sii_nil},	/* uniform4iv */
	{SLIM_TKNAM_DOM712M_uniformMatrix2fv, DOM712_Method_uniformMatrix2fv, 3, DOM712_MethodPreCheck, DOM712__method__uniformMatrix2fv__ProcArray, sii_nil},	/* uniformMatrix2fv */
	{SLIM_TKNAM_DOM712M_uniformMatrix3fv, DOM712_Method_uniformMatrix3fv, 3, DOM712_MethodPreCheck, DOM712__method__uniformMatrix3fv__ProcArray, sii_nil},	/* uniformMatrix3fv */
	{SLIM_TKNAM_DOM712M_uniformMatrix4fv, DOM712_Method_uniformMatrix4fv, 3, DOM712_MethodPreCheck, DOM712__method__uniformMatrix4fv__ProcArray, sii_nil},	/* uniformMatrix4fv */
	{SLIM_TKNAM_DOM712M_useProgram, DOM712_Method_useProgram, 1, DOM712_MethodPreCheck, DOM712__method__useProgram__ProcArray, sii_nil},	/* useProgram */
	{SLIM_TKNAM_DOM712M_validateProgram, DOM712_Method_validateProgram, 1, DOM712_MethodPreCheck, DOM712__method__validateProgram__ProcArray, sii_nil},	/* validateProgram */
	{SLIM_TKNAM_DOM712M_valueOf, DOM712_Method_valueOf, 0, DOM712_MethodPreCheck, DOM712__method__valueOf__ProcArray, sii_nil},	/* valueOf */
	{SLIM_TKNAM_DOM712M_vertexAttrib1f, DOM712_Method_vertexAttrib1f, 2, DOM712_MethodPreCheck, DOM712__method__vertexAttrib1f__ProcArray, sii_nil},	/* vertexAttrib1f */
	{SLIM_TKNAM_DOM712M_vertexAttrib1fv, DOM712_Method_vertexAttrib1fv, 2, DOM712_MethodPreCheck, DOM712__method__vertexAttrib1fv__ProcArray, sii_nil},	/* vertexAttrib1fv */
	{SLIM_TKNAM_DOM712M_vertexAttrib2f, DOM712_Method_vertexAttrib2f, 3, DOM712_MethodPreCheck, DOM712__method__vertexAttrib2f__ProcArray, sii_nil},	/* vertexAttrib2f */
	{SLIM_TKNAM_DOM712M_vertexAttrib2fv, DOM712_Method_vertexAttrib2fv, 2, DOM712_MethodPreCheck, DOM712__method__vertexAttrib2fv__ProcArray, sii_nil},	/* vertexAttrib2fv */
	{SLIM_TKNAM_DOM712M_vertexAttrib3f, DOM712_Method_vertexAttrib3f, 4, DOM712_MethodPreCheck, DOM712__method__vertexAttrib3f__ProcArray, sii_nil},	/* vertexAttrib3f */
	{SLIM_TKNAM_DOM712M_vertexAttrib3fv, DOM712_Method_vertexAttrib3fv, 2, DOM712_MethodPreCheck, DOM712__method__vertexAttrib3fv__ProcArray, sii_nil},	/* vertexAttrib3fv */
	{SLIM_TKNAM_DOM712M_vertexAttrib4f, DOM712_Method_vertexAttrib4f, 5, DOM712_MethodPreCheck, DOM712__method__vertexAttrib4f__ProcArray, sii_nil},	/* vertexAttrib4f */
	{SLIM_TKNAM_DOM712M_vertexAttrib4fv, DOM712_Method_vertexAttrib4fv, 2, DOM712_MethodPreCheck, DOM712__method__vertexAttrib4fv__ProcArray, sii_nil},	/* vertexAttrib4fv */
	{SLIM_TKNAM_DOM712M_vertexAttribPointer, DOM712_Method_vertexAttribPointer, 6, DOM712_MethodPreCheck, DOM712__method__vertexAttribPointer__ProcArray, sii_nil},	/* vertexAttribPointer */
	{SLIM_TKNAM_DOM712M_viewport, DOM712_Method_viewport, 4, DOM712_MethodPreCheck, DOM712__method__viewport__ProcArray, sii_nil},	/* viewport */
};

void
TDOMModuleEntry_SetDOM712IFNameTable(TDOMModuleEntry *self)
{
	self->fIFNameTable = (slim_char **)cSlim_DOM712IFName;
}

void
TDOMModuleEntry_SetDOM712MethodProcTable(TDOMModuleEntry *self)
{
	self->fMethodProcTable = (TDOMMethodProcInfo *)cSlim_DOM712Method_Proc;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */


