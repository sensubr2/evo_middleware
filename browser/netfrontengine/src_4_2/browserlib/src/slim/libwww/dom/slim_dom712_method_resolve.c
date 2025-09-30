/*
	slim_dom712_method_resolve.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/www/dom.h>
#include <slim/private/www/dom712bind.h>

#ifndef SLIM_CONFIG_LOOM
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
	{SLIM_TKNAM_DOM712M_activeTexture, DOM712_Method_activeTexture, 1, DOM712_MethodPreCheck},	/* activeTexture */
	{SLIM_TKNAM_DOM712M_attachShader, DOM712_Method_attachShader, 2, DOM712_MethodPreCheck},	/* attachShader */
	{SLIM_TKNAM_DOM712M_bindAttribLocation, DOM712_Method_bindAttribLocation, 3, DOM712_MethodPreCheck},	/* bindAttribLocation */
	{SLIM_TKNAM_DOM712M_bindBuffer, DOM712_Method_bindBuffer, 2, DOM712_MethodPreCheck},	/* bindBuffer */
	{SLIM_TKNAM_DOM712M_bindFramebuffer, DOM712_Method_bindFramebuffer, 2, DOM712_MethodPreCheck},	/* bindFramebuffer */
	{SLIM_TKNAM_DOM712M_bindRenderbuffer, DOM712_Method_bindRenderbuffer, 2, DOM712_MethodPreCheck},	/* bindRenderbuffer */
	{SLIM_TKNAM_DOM712M_bindTexture, DOM712_Method_bindTexture, 2, DOM712_MethodPreCheck},	/* bindTexture */
	{SLIM_TKNAM_DOM712M_blendColor, DOM712_Method_blendColor, 4, DOM712_MethodPreCheck},	/* blendColor */
	{SLIM_TKNAM_DOM712M_blendEquation, DOM712_Method_blendEquation, 1, DOM712_MethodPreCheck},	/* blendEquation */
	{SLIM_TKNAM_DOM712M_blendEquationSeparate, DOM712_Method_blendEquationSeparate, 2, DOM712_MethodPreCheck},	/* blendEquationSeparate */
	{SLIM_TKNAM_DOM712M_blendFunc, DOM712_Method_blendFunc, 2, DOM712_MethodPreCheck},	/* blendFunc */
	{SLIM_TKNAM_DOM712M_blendFuncSeparate, DOM712_Method_blendFuncSeparate, 4, DOM712_MethodPreCheck},	/* blendFuncSeparate */
	{SLIM_TKNAM_DOM712M_bufferData, DOM712_Method_bufferData, 3, DOM712_MethodPreCheck},	/* bufferData */
	{SLIM_TKNAM_DOM712M_bufferSubData, DOM712_Method_bufferSubData, 3, DOM712_MethodPreCheck},	/* bufferSubData */
	{SLIM_TKNAM_DOM712M_checkFramebufferStatus, DOM712_Method_checkFramebufferStatus, 1, DOM712_MethodPreCheck},	/* checkFramebufferStatus */
	{SLIM_TKNAM_DOM712M_clear, DOM712_Method_clear, 1, DOM712_MethodPreCheck},	/* clear */
	{SLIM_TKNAM_DOM712M_clearColor, DOM712_Method_clearColor, 4, DOM712_MethodPreCheck},	/* clearColor */
	{SLIM_TKNAM_DOM712M_clearDepth, DOM712_Method_clearDepth, 1, DOM712_MethodPreCheck},	/* clearDepth */
	{SLIM_TKNAM_DOM712M_clearStencil, DOM712_Method_clearStencil, 1, DOM712_MethodPreCheck},	/* clearStencil */
	{SLIM_TKNAM_DOM712M_colorMask, DOM712_Method_colorMask, 4, DOM712_MethodPreCheck},	/* colorMask */
	{SLIM_TKNAM_DOM712M_compileShader, DOM712_Method_compileShader, 1, DOM712_MethodPreCheck},	/* compileShader */
	{SLIM_TKNAM_DOM712M_copyTexImage2D, DOM712_Method_copyTexImage2D, 8, DOM712_MethodPreCheck},	/* copyTexImage2D */
	{SLIM_TKNAM_DOM712M_copyTexSubImage2D, DOM712_Method_copyTexSubImage2D, 8, DOM712_MethodPreCheck},	/* copyTexSubImage2D */
	{SLIM_TKNAM_DOM712M_createBuffer, DOM712_Method_createBuffer, 0, DOM712_MethodPreCheck},	/* createBuffer */
	{SLIM_TKNAM_DOM712M_createFramebuffer, DOM712_Method_createFramebuffer, 0, DOM712_MethodPreCheck},	/* createFramebuffer */
	{SLIM_TKNAM_DOM712M_createProgram, DOM712_Method_createProgram, 0, DOM712_MethodPreCheck},	/* createProgram */
	{SLIM_TKNAM_DOM712M_createRenderbuffer, DOM712_Method_createRenderbuffer, 0, DOM712_MethodPreCheck},	/* createRenderbuffer */
	{SLIM_TKNAM_DOM712M_createShader, DOM712_Method_createShader, 1, DOM712_MethodPreCheck},	/* createShader */
	{SLIM_TKNAM_DOM712M_createTexture, DOM712_Method_createTexture, 0, DOM712_MethodPreCheck},	/* createTexture */
	{SLIM_TKNAM_DOM712M_cullFace, DOM712_Method_cullFace, 1, DOM712_MethodPreCheck},	/* cullFace */
	{SLIM_TKNAM_DOM712M_deleteBuffer, DOM712_Method_deleteBuffer, 1, DOM712_MethodPreCheck},	/* deleteBuffer */
	{SLIM_TKNAM_DOM712M_deleteFramebuffer, DOM712_Method_deleteFramebuffer, 1, DOM712_MethodPreCheck},	/* deleteFramebuffer */
	{SLIM_TKNAM_DOM712M_deleteProgram, DOM712_Method_deleteProgram, 1, DOM712_MethodPreCheck},	/* deleteProgram */
	{SLIM_TKNAM_DOM712M_deleteRenderbuffer, DOM712_Method_deleteRenderbuffer, 1, DOM712_MethodPreCheck},	/* deleteRenderbuffer */
	{SLIM_TKNAM_DOM712M_deleteShader, DOM712_Method_deleteShader, 1, DOM712_MethodPreCheck},	/* deleteShader */
	{SLIM_TKNAM_DOM712M_deleteTexture, DOM712_Method_deleteTexture, 1, DOM712_MethodPreCheck},	/* deleteTexture */
	{SLIM_TKNAM_DOM712M_depthFunc, DOM712_Method_depthFunc, 1, DOM712_MethodPreCheck},	/* depthFunc */
	{SLIM_TKNAM_DOM712M_depthMask, DOM712_Method_depthMask, 1, DOM712_MethodPreCheck},	/* depthMask */
	{SLIM_TKNAM_DOM712M_depthRange, DOM712_Method_depthRange, 2, DOM712_MethodPreCheck},	/* depthRange */
	{SLIM_TKNAM_DOM712M_detachShader, DOM712_Method_detachShader, 2, DOM712_MethodPreCheck},	/* detachShader */
	{SLIM_TKNAM_DOM712M_disable, DOM712_Method_disable, 1, DOM712_MethodPreCheck},	/* disable */
	{SLIM_TKNAM_DOM712M_disableVertexAttribArray, DOM712_Method_disableVertexAttribArray, 1, DOM712_MethodPreCheck},	/* disableVertexAttribArray */
	{SLIM_TKNAM_DOM712M_drawArrays, DOM712_Method_drawArrays, 3, DOM712_MethodPreCheck},	/* drawArrays */
	{SLIM_TKNAM_DOM712M_drawElements, DOM712_Method_drawElements, 4, DOM712_MethodPreCheck},	/* drawElements */
	{SLIM_TKNAM_DOM712M_enable, DOM712_Method_enable, 1, DOM712_MethodPreCheck},	/* enable */
	{SLIM_TKNAM_DOM712M_enableVertexAttribArray, DOM712_Method_enableVertexAttribArray, 1, DOM712_MethodPreCheck},	/* enableVertexAttribArray */
	{SLIM_TKNAM_DOM712M_finish, DOM712_Method_finish, 0, DOM712_MethodPreCheck},	/* finish */
	{SLIM_TKNAM_DOM712M_flush, DOM712_Method_flush, 0, DOM712_MethodPreCheck},	/* flush */
	{SLIM_TKNAM_DOM712M_framebufferRenderbuffer, DOM712_Method_framebufferRenderbuffer, 4, DOM712_MethodPreCheck},	/* framebufferRenderbuffer */
	{SLIM_TKNAM_DOM712M_framebufferTexture2D, DOM712_Method_framebufferTexture2D, 5, DOM712_MethodPreCheck},	/* framebufferTexture2D */
	{SLIM_TKNAM_DOM712M_frontFace, DOM712_Method_frontFace, 1, DOM712_MethodPreCheck},	/* frontFace */
	{SLIM_TKNAM_DOM712M_generateMipmap, DOM712_Method_generateMipmap, 1, DOM712_MethodPreCheck},	/* generateMipmap */
	{SLIM_TKNAM_DOM712M_get, DOM712_Method_get, 1, DOM712_MethodPreCheck},	/* get */
	{SLIM_TKNAM_DOM712M_getActiveAttrib, DOM712_Method_getActiveAttrib, 2, DOM712_MethodPreCheck},	/* getActiveAttrib */
	{SLIM_TKNAM_DOM712M_getActiveUniform, DOM712_Method_getActiveUniform, 2, DOM712_MethodPreCheck},	/* getActiveUniform */
	{SLIM_TKNAM_DOM712M_getAttachedShaders, DOM712_Method_getAttachedShaders, 1, DOM712_MethodPreCheck},	/* getAttachedShaders */
	{SLIM_TKNAM_DOM712M_getAttribLocation, DOM712_Method_getAttribLocation, 2, DOM712_MethodPreCheck},	/* getAttribLocation */
	{SLIM_TKNAM_DOM712M_getBufferParameter, DOM712_Method_getBufferParameter, 2, DOM712_MethodPreCheck},	/* getBufferParameter */
	{SLIM_TKNAM_DOM712M_getContextAttributes, DOM712_Method_getContextAttributes, 0, DOM712_MethodPreCheck},	/* getContextAttributes */
	{SLIM_TKNAM_DOM712M_getError, DOM712_Method_getError, 0, DOM712_MethodPreCheck},	/* getError */
	{SLIM_TKNAM_DOM712M_getExtension, DOM712_Method_getExtension, 1, DOM712_MethodPreCheck},	/* getExtension */
	{SLIM_TKNAM_DOM712M_getFloat32, DOM712_Method_getFloat32, 2, DOM712_MethodPreCheck},	/* getFloat32 */
	{SLIM_TKNAM_DOM712M_getFloat64, DOM712_Method_getFloat64, 2, DOM712_MethodPreCheck},	/* getFloat64 */
	{SLIM_TKNAM_DOM712M_getFramebufferAttachmentParameter, DOM712_Method_getFramebufferAttachmentParameter, 3, DOM712_MethodPreCheck},	/* getFramebufferAttachmentParameter */
	{SLIM_TKNAM_DOM712M_getInt16, DOM712_Method_getInt16, 2, DOM712_MethodPreCheck},	/* getInt16 */
	{SLIM_TKNAM_DOM712M_getInt32, DOM712_Method_getInt32, 2, DOM712_MethodPreCheck},	/* getInt32 */
	{SLIM_TKNAM_DOM712M_getInt8, DOM712_Method_getInt8, 1, DOM712_MethodPreCheck},	/* getInt8 */
	{SLIM_TKNAM_DOM712M_getParameter, DOM712_Method_getParameter, 1, DOM712_MethodPreCheck},	/* getParameter */
	{SLIM_TKNAM_DOM712M_getProgramInfoLog, DOM712_Method_getProgramInfoLog, 1, DOM712_MethodPreCheck},	/* getProgramInfoLog */
	{SLIM_TKNAM_DOM712M_getProgramParameter, DOM712_Method_getProgramParameter, 2, DOM712_MethodPreCheck},	/* getProgramParameter */
	{SLIM_TKNAM_DOM712M_getRenderbufferParameter, DOM712_Method_getRenderbufferParameter, 2, DOM712_MethodPreCheck},	/* getRenderbufferParameter */
	{SLIM_TKNAM_DOM712M_getShaderInfoLog, DOM712_Method_getShaderInfoLog, 1, DOM712_MethodPreCheck},	/* getShaderInfoLog */
	{SLIM_TKNAM_DOM712M_getShaderParameter, DOM712_Method_getShaderParameter, 2, DOM712_MethodPreCheck},	/* getShaderParameter */
	{SLIM_TKNAM_DOM712M_getShaderSource, DOM712_Method_getShaderSource, 1, DOM712_MethodPreCheck},	/* getShaderSource */
	{SLIM_TKNAM_DOM712M_getSupportedExtensions, DOM712_Method_getSupportedExtensions, 0, DOM712_MethodPreCheck},	/* getSupportedExtensions */
	{SLIM_TKNAM_DOM712M_getTexParameter, DOM712_Method_getTexParameter, 2, DOM712_MethodPreCheck},	/* getTexParameter */
	{SLIM_TKNAM_DOM712M_getUint16, DOM712_Method_getUint16, 2, DOM712_MethodPreCheck},	/* getUint16 */
	{SLIM_TKNAM_DOM712M_getUint32, DOM712_Method_getUint32, 2, DOM712_MethodPreCheck},	/* getUint32 */
	{SLIM_TKNAM_DOM712M_getUint8, DOM712_Method_getUint8, 1, DOM712_MethodPreCheck},	/* getUint8 */
	{SLIM_TKNAM_DOM712M_getUniform, DOM712_Method_getUniform, 2, DOM712_MethodPreCheck},	/* getUniform */
	{SLIM_TKNAM_DOM712M_getUniformLocation, DOM712_Method_getUniformLocation, 2, DOM712_MethodPreCheck},	/* getUniformLocation */
	{SLIM_TKNAM_DOM712M_getVertexAttrib, DOM712_Method_getVertexAttrib, 2, DOM712_MethodPreCheck},	/* getVertexAttrib */
	{SLIM_TKNAM_DOM712M_getVertexAttribOffset, DOM712_Method_getVertexAttribOffset, 2, DOM712_MethodPreCheck},	/* getVertexAttribOffset */
	{SLIM_TKNAM_DOM712M_hint, DOM712_Method_hint, 2, DOM712_MethodPreCheck},	/* hint */
	{SLIM_TKNAM_DOM712M_initWebGLContextEvent, DOM712_Method_initWebGLContextEvent, 4, DOM712_MethodPreCheck},	/* initWebGLContextEvent */
	{SLIM_TKNAM_DOM712M_isBuffer, DOM712_Method_isBuffer, 1, DOM712_MethodPreCheck},	/* isBuffer */
	{SLIM_TKNAM_DOM712M_isContextLost, DOM712_Method_isContextLost, 0, DOM712_MethodPreCheck},	/* isContextLost */
	{SLIM_TKNAM_DOM712M_isEnabled, DOM712_Method_isEnabled, 1, DOM712_MethodPreCheck},	/* isEnabled */
	{SLIM_TKNAM_DOM712M_isFramebuffer, DOM712_Method_isFramebuffer, 1, DOM712_MethodPreCheck},	/* isFramebuffer */
	{SLIM_TKNAM_DOM712M_isProgram, DOM712_Method_isProgram, 1, DOM712_MethodPreCheck},	/* isProgram */
	{SLIM_TKNAM_DOM712M_isRenderbuffer, DOM712_Method_isRenderbuffer, 1, DOM712_MethodPreCheck},	/* isRenderbuffer */
	{SLIM_TKNAM_DOM712M_isShader, DOM712_Method_isShader, 1, DOM712_MethodPreCheck},	/* isShader */
	{SLIM_TKNAM_DOM712M_isTexture, DOM712_Method_isTexture, 1, DOM712_MethodPreCheck},	/* isTexture */
	{SLIM_TKNAM_DOM712M_lineWidth, DOM712_Method_lineWidth, 1, DOM712_MethodPreCheck},	/* lineWidth */
	{SLIM_TKNAM_DOM712M_linkProgram, DOM712_Method_linkProgram, 1, DOM712_MethodPreCheck},	/* linkProgram */
	{SLIM_TKNAM_DOM712M_pixelStorei, DOM712_Method_pixelStorei, 2, DOM712_MethodPreCheck},	/* pixelStorei */
	{SLIM_TKNAM_DOM712M_polygonOffset, DOM712_Method_polygonOffset, 2, DOM712_MethodPreCheck},	/* polygonOffset */
	{SLIM_TKNAM_DOM712M_readPixels, DOM712_Method_readPixels, 7, DOM712_MethodPreCheck},	/* readPixels */
	{SLIM_TKNAM_DOM712M_renderbufferStorage, DOM712_Method_renderbufferStorage, 4, DOM712_MethodPreCheck},	/* renderbufferStorage */
	{SLIM_TKNAM_DOM712M_sampleCoverage, DOM712_Method_sampleCoverage, 2, DOM712_MethodPreCheck},	/* sampleCoverage */
	{SLIM_TKNAM_DOM712M_scissor, DOM712_Method_scissor, 4, DOM712_MethodPreCheck},	/* scissor */
	{SLIM_TKNAM_DOM712M_set, DOM712_Method_set, 1, DOM712_MethodPreCheck},	/* set */
	{SLIM_TKNAM_DOM712M_setFloat32, DOM712_Method_setFloat32, 3, DOM712_MethodPreCheck},	/* setFloat32 */
	{SLIM_TKNAM_DOM712M_setFloat64, DOM712_Method_setFloat64, 3, DOM712_MethodPreCheck},	/* setFloat64 */
	{SLIM_TKNAM_DOM712M_setInt16, DOM712_Method_setInt16, 3, DOM712_MethodPreCheck},	/* setInt16 */
	{SLIM_TKNAM_DOM712M_setInt32, DOM712_Method_setInt32, 3, DOM712_MethodPreCheck},	/* setInt32 */
	{SLIM_TKNAM_DOM712M_setInt8, DOM712_Method_setInt8, 2, DOM712_MethodPreCheck},	/* setInt8 */
	{SLIM_TKNAM_DOM712M_setUint16, DOM712_Method_setUint16, 3, DOM712_MethodPreCheck},	/* setUint16 */
	{SLIM_TKNAM_DOM712M_setUint32, DOM712_Method_setUint32, 3, DOM712_MethodPreCheck},	/* setUint32 */
	{SLIM_TKNAM_DOM712M_setUint8, DOM712_Method_setUint8, 2, DOM712_MethodPreCheck},	/* setUint8 */
	{SLIM_TKNAM_DOM712M_shaderSource, DOM712_Method_shaderSource, 2, DOM712_MethodPreCheck},	/* shaderSource */
	{SLIM_TKNAM_DOM712M_stencilFunc, DOM712_Method_stencilFunc, 3, DOM712_MethodPreCheck},	/* stencilFunc */
	{SLIM_TKNAM_DOM712M_stencilFuncSeparate, DOM712_Method_stencilFuncSeparate, 4, DOM712_MethodPreCheck},	/* stencilFuncSeparate */
	{SLIM_TKNAM_DOM712M_stencilMask, DOM712_Method_stencilMask, 1, DOM712_MethodPreCheck},	/* stencilMask */
	{SLIM_TKNAM_DOM712M_stencilMaskSeparate, DOM712_Method_stencilMaskSeparate, 2, DOM712_MethodPreCheck},	/* stencilMaskSeparate */
	{SLIM_TKNAM_DOM712M_stencilOp, DOM712_Method_stencilOp, 3, DOM712_MethodPreCheck},	/* stencilOp */
	{SLIM_TKNAM_DOM712M_stencilOpSeparate, DOM712_Method_stencilOpSeparate, 4, DOM712_MethodPreCheck},	/* stencilOpSeparate */
	{SLIM_TKNAM_DOM712M_subarray, DOM712_Method_subarray, 2, DOM712_MethodPreCheck},	/* subarray */
	{SLIM_TKNAM_DOM712M_texImage2D, DOM712_Method_texImage2D, 6, DOM712_MethodPreCheck},	/* texImage2D */
	{SLIM_TKNAM_DOM712M_texParameterf, DOM712_Method_texParameterf, 3, DOM712_MethodPreCheck},	/* texParameterf */
	{SLIM_TKNAM_DOM712M_texParameteri, DOM712_Method_texParameteri, 3, DOM712_MethodPreCheck},	/* texParameteri */
	{SLIM_TKNAM_DOM712M_texSubImage2D, DOM712_Method_texSubImage2D, 7, DOM712_MethodPreCheck},	/* texSubImage2D */
	{SLIM_TKNAM_DOM712M_toString, DOM712_Method_toString, 0, DOM712_MethodPreCheck},	/* toString */
	{SLIM_TKNAM_DOM712M_uniform1f, DOM712_Method_uniform1f, 2, DOM712_MethodPreCheck},	/* uniform1f */
	{SLIM_TKNAM_DOM712M_uniform1fv, DOM712_Method_uniform1fv, 2, DOM712_MethodPreCheck},	/* uniform1fv */
	{SLIM_TKNAM_DOM712M_uniform1i, DOM712_Method_uniform1i, 2, DOM712_MethodPreCheck},	/* uniform1i */
	{SLIM_TKNAM_DOM712M_uniform1iv, DOM712_Method_uniform1iv, 2, DOM712_MethodPreCheck},	/* uniform1iv */
	{SLIM_TKNAM_DOM712M_uniform2f, DOM712_Method_uniform2f, 3, DOM712_MethodPreCheck},	/* uniform2f */
	{SLIM_TKNAM_DOM712M_uniform2fv, DOM712_Method_uniform2fv, 2, DOM712_MethodPreCheck},	/* uniform2fv */
	{SLIM_TKNAM_DOM712M_uniform2i, DOM712_Method_uniform2i, 3, DOM712_MethodPreCheck},	/* uniform2i */
	{SLIM_TKNAM_DOM712M_uniform2iv, DOM712_Method_uniform2iv, 2, DOM712_MethodPreCheck},	/* uniform2iv */
	{SLIM_TKNAM_DOM712M_uniform3f, DOM712_Method_uniform3f, 4, DOM712_MethodPreCheck},	/* uniform3f */
	{SLIM_TKNAM_DOM712M_uniform3fv, DOM712_Method_uniform3fv, 2, DOM712_MethodPreCheck},	/* uniform3fv */
	{SLIM_TKNAM_DOM712M_uniform3i, DOM712_Method_uniform3i, 4, DOM712_MethodPreCheck},	/* uniform3i */
	{SLIM_TKNAM_DOM712M_uniform3iv, DOM712_Method_uniform3iv, 2, DOM712_MethodPreCheck},	/* uniform3iv */
	{SLIM_TKNAM_DOM712M_uniform4f, DOM712_Method_uniform4f, 5, DOM712_MethodPreCheck},	/* uniform4f */
	{SLIM_TKNAM_DOM712M_uniform4fv, DOM712_Method_uniform4fv, 2, DOM712_MethodPreCheck},	/* uniform4fv */
	{SLIM_TKNAM_DOM712M_uniform4i, DOM712_Method_uniform4i, 5, DOM712_MethodPreCheck},	/* uniform4i */
	{SLIM_TKNAM_DOM712M_uniform4iv, DOM712_Method_uniform4iv, 2, DOM712_MethodPreCheck},	/* uniform4iv */
	{SLIM_TKNAM_DOM712M_uniformMatrix2fv, DOM712_Method_uniformMatrix2fv, 3, DOM712_MethodPreCheck},	/* uniformMatrix2fv */
	{SLIM_TKNAM_DOM712M_uniformMatrix3fv, DOM712_Method_uniformMatrix3fv, 3, DOM712_MethodPreCheck},	/* uniformMatrix3fv */
	{SLIM_TKNAM_DOM712M_uniformMatrix4fv, DOM712_Method_uniformMatrix4fv, 3, DOM712_MethodPreCheck},	/* uniformMatrix4fv */
	{SLIM_TKNAM_DOM712M_useProgram, DOM712_Method_useProgram, 1, DOM712_MethodPreCheck},	/* useProgram */
	{SLIM_TKNAM_DOM712M_validateProgram, DOM712_Method_validateProgram, 1, DOM712_MethodPreCheck},	/* validateProgram */
	{SLIM_TKNAM_DOM712M_valueOf, DOM712_Method_valueOf, 0, DOM712_MethodPreCheck},	/* valueOf */
	{SLIM_TKNAM_DOM712M_vertexAttrib1f, DOM712_Method_vertexAttrib1f, 2, DOM712_MethodPreCheck},	/* vertexAttrib1f */
	{SLIM_TKNAM_DOM712M_vertexAttrib1fv, DOM712_Method_vertexAttrib1fv, 2, DOM712_MethodPreCheck},	/* vertexAttrib1fv */
	{SLIM_TKNAM_DOM712M_vertexAttrib2f, DOM712_Method_vertexAttrib2f, 3, DOM712_MethodPreCheck},	/* vertexAttrib2f */
	{SLIM_TKNAM_DOM712M_vertexAttrib2fv, DOM712_Method_vertexAttrib2fv, 2, DOM712_MethodPreCheck},	/* vertexAttrib2fv */
	{SLIM_TKNAM_DOM712M_vertexAttrib3f, DOM712_Method_vertexAttrib3f, 4, DOM712_MethodPreCheck},	/* vertexAttrib3f */
	{SLIM_TKNAM_DOM712M_vertexAttrib3fv, DOM712_Method_vertexAttrib3fv, 2, DOM712_MethodPreCheck},	/* vertexAttrib3fv */
	{SLIM_TKNAM_DOM712M_vertexAttrib4f, DOM712_Method_vertexAttrib4f, 5, DOM712_MethodPreCheck},	/* vertexAttrib4f */
	{SLIM_TKNAM_DOM712M_vertexAttrib4fv, DOM712_Method_vertexAttrib4fv, 2, DOM712_MethodPreCheck},	/* vertexAttrib4fv */
	{SLIM_TKNAM_DOM712M_vertexAttribPointer, DOM712_Method_vertexAttribPointer, 6, DOM712_MethodPreCheck},	/* vertexAttribPointer */
	{SLIM_TKNAM_DOM712M_viewport, DOM712_Method_viewport, 4, DOM712_MethodPreCheck},	/* viewport */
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
#endif /* !SLIM_CONFIG_LOOM */
