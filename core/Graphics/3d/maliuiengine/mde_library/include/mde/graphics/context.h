/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_CONTEXT_H_
#define _MDE_CONTEXT_H_

#include <mde/templates/string.h>
#include <mde/platform.h>
#include <mde/graphics/buffer.h>
#include <mde/graphics/texture2d.h>
#include <mde/graphics/texture_cube.h>
#include <mde/graphics/program.h>
#include <mde/graphics/shader.h>


namespace MDE
{
	/**
		@defgroup Graphics Graphics Unit
		This unit contains abstract interfaces which encapsulates creation an management of GL objects.
	*/

	/**
		Abstract interface which wraps creation of GL-objects.
		@ingroup Graphics
	*/
	class Context: public Object
	{
	public:
        EGLConfig  Config;
        EGLSurface surface;
        EGLDisplay display;
        EGLContext context;

		/**
			Makes this context current.
			Only one context can be current at a time. 
		*/
		virtual void makeCurrent() = 0;
		/**
			Returns the Display and Window of the current context
		*/
		virtual void* getDisplay() = 0;
		virtual void* getWindow() = 0;
		/**
			Returns the width of the back buffer, in pixels.
			@return The width of the back buffer, in pixels.
		*/
		virtual unsigned int getWidth() = 0;

		/**
			Returns the height of the back buffer, in pixels.
			@return The height of the back buffer, in pixels.
		*/
		virtual unsigned int getHeight() = 0;

		/**
			Updates the context, swapping buffers.
			This function should be called every frame. If this function returns null, the context should
			be closed (i.e. because the window has been closed by the operating system or user input).
			@code 
				Managed<Context> c = system->createContext();
				while (c->update())
				{
					// Draw scene
				}
			@endcode
			@return Returns false if the system wants the context to close .
		*/
		virtual bool update() = 0;

		/**
			Creates a buffer for vertex or index data.
			The target parameter should be GL_ARRAY_BUFFER or GL_ELEMENT_ARRAY_BUFFER. The stride is the 
			distance, in bytes, between each element in the	buffer. For vertices, this is the distance 
			between each vertex. For example, if you have 3 float components for position and two byte
			components for texture cooridnates interleaved, your stride should be 3*4 + 2*1 = 14.
			For indices, this is the size of each index value, in bytes (unsigned int=4, unsigned short=2,
			unsigned byte=1). Stride can not be 0. 
			Example:
			@code
				Managed<Buffer> vertexBuffer = c->createBuffer(GL_ARRAY_BUFFER, 14*3, 14);
			@endcode
			@param target The buffer target. Must be GL_ARRAY_BUFFER or GL_ELEMENT_ARRAY_BUFFER
			@param sizeInBytes The size, in bytes, of the buffer. 
			@param stride The stride, in bytes, between each element in the buffer (see above).
			@see Buffer
			@throws MDE::Exception If any parameters are invalid
		*/
		virtual Buffer* createBuffer(GLenum target, unsigned int sizeInBytes, unsigned int stride) = 0;

		/**
			Creates a vertex declaration from an array of vertex element descriptors.
			This function converts an array of VertexElement objects into a VertexDeclaration object. 
			VertexDeclaration objects must be used when drawing geometry to describe how the vertex data
			should be read from the vertex buffers. The parameters are copied and converted into a GL-API
			specific format. Once the VertexDeclaration object is created, the VertexElement descriptors
			are no longer needed by the library.
			Example:
			@code
				// This creates a vertex declaration for {float POSITION[3]; char TEXCOORD[2]} 
				// interleaved from stream 0.
				VertexElement elm[2];
				elm[0].semantic = POSITION;
				elm[0].type = GL_FLOAT;
				elm[0].components = 3;
				elm[0].stride = 14;
				elm[0].offset = 0;
				elm[0].stream = 0;
				elm[1].semantic = TEXCOORD0;
				elm[1].type = GL_BYTE;
				elm[1].components = 2;
				elm[1].stride = 14;
				elm[1].offset = 12;
				elm[1].stream = 0;
				Managed<VertexDeclaration> vdecl = context->createVertexDeclaration(elm, 2);
			@endcode
			@param elements Pointer to the first VertexElement to create the VertexDeclaration from.
			@param count Number of elements in the elements array. Minimum 1.
			@return A VertexDeclaration object configured as indicated by the parameters.
			@see VertexDeclaration
			@see VertexElement
			@see Semantic
			@throws MDE::Exception If any parameters are invalid, or the VertexElement descriptors contains errors or are unsupported.
		*/
		virtual VertexDeclaration* createVertexDeclaration(VertexElement* elements, unsigned int count) = 0;

		/**
			Creates an empty 2-dimensional texture object
			@return An empty Texture2D object.
			@see Texture2D
		*/
		virtual Texture2D* createTexture2D() = 0;

		/**
			Creates an empty cube texture object
			@return An empty TextureCube object.
			@see TextureCube
		*/
		virtual TextureCube* createTextureCube() = 0;
		
		/**
			Compiles GLSL source code int a new Shader object.
			The GLSL source string is compiled into a new Shader object of the given type, which is
			returned. 
			@param type The shader type. Must be GL_VERTEX_SHADER or GL_FRAGMENT_SHADER.
			@param source A string containing the GLSL source code.
			@return A shader object representing the compiled shader source.
			@see createProgram()
			@see Shader
			@see Program
			@throws MDE::Exception If the compilation of the shader failed.
			@throws MDE::NotSupportedException If shaders are not supported for this context
		*/
		virtual Shader* createShader(GLenum type, String source) = 0;

		/**
			Creates a GL program object from two shader objects.
			Combines and links the vertex and fragment shader objects into a program object.
			@param vertexShader A Shader object containing the compiled vertex shader.
			@param fragmentShader A Shader object containing the compiled fragment shader.
			@return A Program object containing the linked program.
			@see createShader()
			@see Shader
			@see Program
			@throws MDE::Exception If the parameters are of the wrong type, or the linking fails.
			@throws MDE::NotSupportedException If shaders are not supported for this context.
		*/		
		virtual Program* createProgram(Shader* vertexShader, Shader* fragmentShader) = 0;

		/**
			Sets the active vertex declaration.
			Sets the vertex declaration to be used with the subsequent draw calls. The vertex declaration
			is active until the next call to this function.
			@param vdecl The vertex declaration to use with the subsequent draw calls.
			@see VertexDeclaration
			@see createVertexDeclaration
			@throws MDE::Exception If the vdecl parameter is invalid.
		*/
		virtual void setVertexDeclaration(VertexDeclaration* vdecl) = 0;

		/**
			Binds a vertex buffer to a stream.
			Sets the stream source to a vertex buffer for the subsequent draw calls. There are 16 [0..15] streams in total,
			which can be set to the same or different vertex buffers. A vertex buffer is bound to the stream until
			it is replaced by another call to setVertexBuffer with the same stream index. A stream can not be set
			to null, as this is not necessary; a stream is simply ignored if the active VertexDeclaration does not
			use data from it.
			@param stream Index of the stream to bind a vertex buffer to.
			@param vbuffer The vertex buffer to bind to the stream
			@see Buffer
			@throws MDE::Exception If the stream index is outside the range, or the vbuffer parameter is invalid.
		*/
		virtual void setVertexBuffer(unsigned int stream, Buffer* vbuffer) = 0;

		/**
			Sets the active program.
			Sets the program which will be used for the subsequent draw calls. Only one program can be used at a
			time. A program is active until it is replaced by another call to setProgram(). All uniforms are set
			to their default values when the active program is changed.
			Note that all programs MUST be set by using this function, if you try to set a program manually by using
			glUseProgram, the program will not be registred by the context.
			@param program The program to set active.
			@throws MDE::Exception If the parameter is invalid
		*/
		virtual void setProgram(Program* program) = 0;

		/**
			Writes values to uniform scalars or vectors of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param name Name of the uniform to write values to.
			@param vecSize Number of vector components, must be 1, 2, 3 or 4.
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param value Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniform(String name, int vecSize, int elementCount, const float* const value) = 0;

		/**
			Writes a value to a single uniform scalar of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param name Name of the uniform to write values to.
			@param scalar The float value to write to the uniform.
		*/
		virtual void setUniform(String name, float scalar) = 0;

		/**
			Writes a value to a single uniform scalar of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param name Name of the uniform to write values to.
			@param scalar The int value to write to the uniform.
		*/
		virtual void setUniform(String name, int scalar) = 0;

		/**
			Writes values to uniform scalars of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param name Name of the uniform to write values to.
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param scalars Pointer to the float values to write to the uniform.
		*/
		virtual void setUniform(String name, int elementCount, const float* const scalars) = 0;

		/**
			Writes a value to a single uniform vec2 of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param name Name of the uniform to write values to.
			@param vector The vec2 value to write to the uniform.
		*/
		virtual void setUniform(String name, const vec2& vector) = 0;

		/**
			Writes values to uniform vec2's of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param name Name of the uniform to write values to.
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param vectors Pointer to the float values to write to the uniform.
		*/
		virtual void setUniform(String name, int elementCount, const vec2* const vectors) = 0;

		/**
			Writes a value to a single uniform vec3 of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param name Name of the uniform to write values to.
			@param vector The vec3 value to write to the uniform.
		*/
		virtual void setUniform(String name, const vec3& vector) = 0;

		/**
			Writes values to uniform vec3's of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param name Name of the uniform to write values to.
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param vectors Pointer to the float values to write to the uniform.
		*/
		virtual void setUniform(String name, int elementCount, const vec3* const vectors) = 0;

		/**
			Writes a value to a single uniform vec2 of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param name Name of the uniform to write values to.
			@param vector The vec4 value to write to the uniform.
		*/
		virtual void setUniform(String name, const vec4& vector) = 0;

		/**
			Writes values to uniform vec3's of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param name Name of the uniform to write values to.
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param scalars Pointer to the float values to write to the uniform.
		*/
		virtual void setUniform(String name, int elementCount, const vec4* const vectors) = 0;

		/**
			Writes values to uniform scalars or vectors of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().			
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param vecSize Number of vector components, must be 1, 2, 3 or 4.
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param value Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniform(GLint location, int vecSize, int elementCount, const float* const value) = 0;

		/**
			Writes values to uniform scalars of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param value Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniform(GLint location, int elementCount, const float* const scalars) = 0;

		/**
			Writes a value to a vec2 of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param vector The vec2 value to write to the uniform.
		*/
		virtual void setUniform(GLint location, const vec2& vector) = 0;

		/**
			Writes values to uniform vec2's of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param vectors Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniform(GLint location, int elementCount, const vec2* const vectors) = 0;

		/**
			Writes a value to a vec3 of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param vector The vec3 value to write to the uniform.
		*/
		virtual void setUniform(GLint location, const vec3& vector) = 0;

		/**
			Writes values to uniform vec3's of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param vectors Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniform(GLint location, int elementCount, const vec3* const vectors) = 0;

		/**
			Writes a value to a vec4 of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param vector The vec4 value to write to the uniform.
		*/
		virtual void setUniform(GLint location, const vec4& vector) = 0;
		
		/**
			Writes values to uniform vec4's of the active program.
			The program has to be set as the active program using Context::setProgram before this function works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().		
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param vectors Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniform(GLint location, int elementCount, const vec4* const vectors) = 0;
		
		/**
			Writes values to uniform matrices of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().
			@param name Name of the uniform to write values to
			@param matSize Size of the matrices, must be 2 (for 2x2), 3 (for 3x3) or 4 (for 4x4).
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param value Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniformMatrix(String name, int matSize, int elementCount, const float* const value) = 0;

		/**
			Writes values to a uniform matrix of size 2x2 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().
			@param name Name of the uniform to write values to
			@param matrix Reference to the matrix to write.
			@see setProgram
		*/
		virtual void setUniformMatrix(String name, const mat2& matrix) = 0;
		
		/**
			Writes values to uniform matrices of size 2x2 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().
			@param name Name of the uniform to write values to
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param matrices Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniformMatrix(String name, int elementCount, const mat2* const matrices) = 0;

		/**
			Writes values to a uniform matrix of size 3x3 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().
			@param name Name of the uniform to write values to
			@param matrix Reference to the matrix to write.
			@see setProgram
		*/
		virtual void setUniformMatrix(String name, const mat3& matrix) = 0;

		/**
			Writes values to uniform matrices of size 3x3 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().
			@param name Name of the uniform to write values to
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param matrices Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniformMatrix(String name, int elementCount, const mat3* const matrices) = 0;

		/**
			Writes values to a uniform matrix of size 4x4 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().
			@param name Name of the uniform to write values to
			@param matrix Reference to the matrix to write.
			@see setProgram
		*/
		virtual void setUniformMatrix(String name, const mat4& matrix) = 0;

		/**
			Writes values to uniform matrices of size 4x4 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().
			@param name Name of the uniform to write values to
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param matrices Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniformMatrix(String name, int elementCount, const mat4* const matrices) = 0;

		/**
			Writes values to uniform matrices of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by setProgram().
			Note that the context might choose not to actually set the uniforms before the subsequent call to 
			drawArrays or drawElements().
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param matSize Size of the matrices, must be 2 (for 2x2), 3 (for 3x3) or 4 (for 4x4).
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param value Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniformMatrix(GLint location, int matSize, int elementCount, const float* const value) = 0;

		/**
			Writes values to a uniform matrix of size 2x2 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param matrix Reference to the matrix to write.
			@see setProgram
		*/
		virtual void setUniformMatrix(GLint location, const mat2& matrix) = 0;

		/**
			Writes values to uniform matrices of size 2x2 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by setProgram().
			Note that the context might choose not to actually set the uniforms before the subsequent call to 
			drawArrays or drawElements().
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param value Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniformMatrix(GLint location, int elementCount, const mat2* const matrices) = 0;

		/**
			Writes values to a uniform matrix of size 3x3 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param matrix Reference to the matrix to write.
			@see setProgram
		*/
		virtual void setUniformMatrix(GLint location, const mat3& matrix) = 0;

		/**
			Writes values to uniform matrices of size 3x3 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by setProgram().
			Note that the context might choose not to actually set the uniforms before the subsequent call to 
			drawArrays or drawElements().
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param value Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniformMatrix(GLint location, int elementCount, const mat3* const matrices) = 0;

		/**
			Writes values to a uniform matrix of size 4x4 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by Context::setProgram().
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param matrix Reference to the matrix to write.
			@see setProgram
		*/
		virtual void setUniformMatrix(GLint location, const mat4& matrix) = 0;

		/**
			Writes values to uniform matrices of size 4x4 of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			All uniforms are reset (to undefined values) when the active program is changed by setProgram().
			Note that the context might choose not to actually set the uniforms before the subsequent call to 
			drawArrays or drawElements().
			@param location Location of the uniform, retrieved by Program::getUniformLocation()
			@param elementCount Number of elements in the array to write. For single values use 1.
			@param value Pointer to the float values to write to the uniform.
			@see setProgram
		*/
		virtual void setUniformMatrix(GLint location, int elementCount, const mat4* const matrices) = 0;


		/**
			Assigns a texture to a sampler of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			Using this feature is equivalent to allocating texture stages manually and setting the sampler
			to the texture stage index using setUniform(). 
			If the uniform does not exist, nothing happens.
			All uniforms are reset when the active program is changed by setProgram().
			Note that the context might choose not to actually set the uniforms before the subsequent call to 
			drawArrays or drawElements().
			@param name Name of the sampler uniform.
			@param texture Texture object to assign to the sampler
			@see setProgram
		*/
		virtual void setUniformSampler(String name, Texture* texture) = 0;

		/**
			Assigns a texture to a sampler of the active program.
			A program has to be set as the active program using Context::setProgram before this funcion works.
			Using this feature is equivalent to allocating texture stages manually and setting the sampler
			to the texture stage index using setUniform(). 
			If the uniform does not exist, nothing happens.
			All uniforms are reset when the active program is changed by setProgram().
			Note that the context might choose not to actually set the uniforms before the subsequent call to 
			drawArrays() or drawElements().
			@param location Location of the sampler uniform, retrieved by Program::getUniformLocation().
			@param texture Texture object to assign to the sampler
			@see setProgram
		*/
		virtual void setUniformSampler(GLint location, Texture* texture) = 0;


		/**
			Draws indexed primitives.
			Draws indexed primitives using the current program, vertex declaration and vertex buffers, and the 
			given index buffer.
			@param primitiveType A GLenum specifying the type of primitives to draw (i.e. GL_TRIANGLES)
			@param firstIndex The first index in the indexbuffer to draw.
			@param primitiveCount The number of primitives after the first index to draw.
			@param ibuffer A Buffer object containing the index data.
			@see Buffer
			@throws MDE::Exception if any of the parameters are invalid
		*/
		virtual void drawElements(GLenum primitiveType, unsigned int firstIndex, unsigned int primitiveCount, Buffer* ibuffer) = 0;

		/**
			Draws unindexed primitives.
			Draws unindexed primitives using the current program, vertex declaration and vertex buffers.
			@param primitiveType A GLenum specifying the type of primitives to draw (i.e. GL_TRIANGLES)
			@param firstVertex Index of the first vertex to draw
			@param primitiveCount Number of primitives after the first vertex to draw.
			@see Buffer
			@throws MDE::Exception if any of the parameters are invalid
		*/
		virtual void drawArrays(GLenum primitiveType, unsigned int firstVertex, unsigned int primitiveCount) = 0;

		/**
		Sets the attributes of the created windows - whether to disable the min-max buttons
		*/
		virtual void setWindowStyle(bool maxButton, bool minButton)= 0;


	};
}

#endif //_MDE_CONTEXT_H_
