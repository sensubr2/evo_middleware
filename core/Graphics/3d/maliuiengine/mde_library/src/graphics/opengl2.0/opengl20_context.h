/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_OPENGL20_CONTEXT_H_
#define _MDE_OPENGL20_CONTEXT_H_

#include <mde/graphics/context.h>
#include <mde/platform.h>

#include "opengl20_buffer.h"
#include "opengl20_texture2d.h"
#include "opengl20_texture_cube.h"
#include "opengl20_program.h"
#include "opengl20_shader.h"

#include "platform_context.h"

namespace MDEImpl
{
	class OpenGL20Buffer;
	class OpenGL20VertexDeclaration;
	class OpenGL20Program;

	/**
		Implements only the OpenGL2.0-specific parts of a context.
		Inherits the system-specific parts of the contxt from PlatformContext.
		See MDE::Context documentation for details on the interface.
	*/
	class OpenGL20Context: public PlatformContext
	{
		OpenGL20Buffer* vertexBuffers[16];
		bool vertexBuffersChanged;
		OpenGL20VertexDeclaration* currentVertexDeclaration;
		OpenGL20VertexDeclaration* nextVertexDeclaration;
		OpenGL20Program* currentProgram;
		OpenGL20Program* nextProgram;
	public:
		OpenGL20Context(unsigned int width, unsigned int height): PlatformContext(width, height),
			  vertexBuffersChanged(false),
			  currentVertexDeclaration(NULL),
			  nextVertexDeclaration(NULL),
			  currentProgram(NULL),
			  nextProgram(NULL)
		{
			for (int i = 0; i < 16; i++) vertexBuffers[i] = NULL;
		}

		OpenGL20Context(void* window): PlatformContext(window),
			  vertexBuffersChanged(false),
			  currentVertexDeclaration(NULL),
			  nextVertexDeclaration(NULL),
			  currentProgram(NULL),
			  nextProgram(NULL)
		{
			for (int i = 0; i < 16; i++) vertexBuffers[i] = NULL;
		}

		~OpenGL20Context()
		{
			MDE_CHECK_GL_ERROR
			glUseProgram(0);
			if(nextVertexDeclaration) nextVertexDeclaration->release();
			if(currentVertexDeclaration) currentVertexDeclaration->release();
			if(currentProgram) currentProgram->release();
			if(nextProgram) nextProgram->release();

		}

		MDE::Buffer* createBuffer(GLenum target, unsigned int sizeInBytes, unsigned int stride)
		{
			return new OpenGL20Buffer(target, sizeInBytes, stride);
		}


		MDE::VertexDeclaration* createVertexDeclaration(MDE::VertexElement* elements, unsigned int count)
		{
			MDE_DEBUG_ASSERT(elements, "Context::createVertexDeclaration(): Elements was NULL");
			MDE_DEBUG_ASSERT(count, "Context::createVertexDeclaration(): count was 0");
			return new OpenGL20VertexDeclaration(elements, count);
		}

		MDE::Texture2D* createTexture2D()
		{
			return new OpenGL20Texture2D();
		}

		MDE::TextureCube* createTextureCube()
		{
			return new OpenGL20TextureCube();
		}

		MDE::Shader* createShader(GLenum type, MDE::String source)
		{
			return new OpenGL20Shader(type, source);
		}

		MDE::Program* createProgram(MDE::Shader* vertexShader, MDE::Shader* fragmentShader)
		{
			MDE_DEBUG_ASSERT(vertexShader, "Context::createProgram(): Vertex shader was NULL");
			MDE_DEBUG_ASSERT(fragmentShader, "Context::CreateProgram(): Fragment shader was NULL");
			return new OpenGL20Program(vertexShader, fragmentShader);
		}

		void setVertexDeclaration(MDE::VertexDeclaration* vdecl)
		{
			MDE_DEBUG_ASSERT(vdecl, "Context::setVertexDeclaration(): Vertex declaration was NULL");
			if (nextVertexDeclaration) nextVertexDeclaration->release();
			nextVertexDeclaration = (OpenGL20VertexDeclaration*)vdecl;
			nextVertexDeclaration->addRef();
		}

		void setVertexBuffer(unsigned int stream, MDE::Buffer* vbuffer)
		{
			MDE_DEBUG_ASSERT(stream < 16, "Context::setVertexBuffer(): Invalid stream index");
			MDE_DEBUG_ASSERT(vbuffer, "Context::setVertexBuffer(): Vertex buffer was NULL");
			MDE_DEBUG_ASSERT(vbuffer->getTarget()==GL_ARRAY_BUFFER, "Context::setVertexBuffer(): Vertex buffer is not a valid vertex buffer");
			if (vertexBuffers[stream] != vbuffer)
			{
				vertexBuffersChanged = true;
				if (vertexBuffers[stream]) vertexBuffers[stream]->release();
				vertexBuffers[stream] = (OpenGL20Buffer*)vbuffer;
				vertexBuffers[stream]->addRef();
			}
		}

		void setProgram(MDE::Program* program)
		{
			MDE_CHECK(program, "Context::setProgram(): Program was NULL");
			glUseProgram(program->getHandle());
			if (nextProgram) nextProgram->release();
			nextProgram = (OpenGL20Program*)program;
			nextProgram->addRef();
		}

		void setUniform(MDE::String name, int vecSize, int elementCount, const float* const value)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			MDE_CHECK(((vecSize >=1)&&(vecSize <=4)), "Wrong vector size (min 1, max 4)");
			GLint loc = glGetUniformLocation(nextProgram->getHandle(), name.getCharString());
			setUniform(loc, vecSize, elementCount, value);			
		}

		void setUniform(GLint loc, int vecSize, int elementCount, const float* const value)
		{
			if (loc == -1) return;
			switch (vecSize)
			{
			case 1: glUniform1fv(loc, elementCount, value); break;
			case 2: glUniform2fv(loc, elementCount, value); break;
			case 3: glUniform3fv(loc, elementCount, value); break;
			case 4: glUniform4fv(loc, elementCount, value); break;
			default:
				MDE_GENERAL_ERROR("Invalid vector size");
			}
			MDE_CHECK_GL_ERROR
		}

		void setUniformMatrix(MDE::String name, int matSize, int elementCount, const float* const value)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			MDE_CHECK(((matSize >=2)&&(matSize <=4)), "Wrong matrix size (min 2, max 4)");
			GLint loc = glGetUniformLocation(nextProgram->getHandle(), name.getCharString());
			setUniformMatrix(loc, matSize, elementCount, value);
		}

		void setUniformMatrix(GLint loc, int vecSize, int elementCount, const float* const value)
		{
			if (loc == -1) return;
			switch (vecSize)
			{
			case 2: glUniformMatrix2fv(loc, elementCount, GL_FALSE, value); break;
			case 3: glUniformMatrix3fv(loc, elementCount, GL_FALSE, value); break;
			case 4: glUniformMatrix4fv(loc, elementCount, GL_FALSE, value); break;
			default:
				MDE_GENERAL_ERROR("invalid matrix size");
			}
			MDE_CHECK_GL_ERROR
		}

		virtual void setUniform(MDE::String name, float value)
		{
			setUniform(name, 1, 1, &value);
		}

		virtual void setUniform(MDE::String name, int value)
		{
			MDE_DEBUG_ASSERT(nextProgram, "Attempting to get a uniform location before a program is set active.");
			GLint loc = glGetUniformLocation(nextProgram->getHandle(), name.getCharString());
			if (loc != -1) glUniform1i(loc, value); 
			MDE_CHECK_GL_ERROR
		}

		virtual void setUniform(MDE::String name, const MDE::vec2& vector)
		{
			setUniform(name, 2, 1, vector.coord);
		}

		virtual void setUniform(MDE::String name, const MDE::vec3& vector)
		{
			setUniform(name, 3, 1, vector.coord);
		}

		virtual void setUniform(MDE::String name, const MDE::vec4& vector)
		{
			setUniform(name, 4, 1, vector.coord);
		}

		virtual void setUniform(GLint location, const MDE::vec2& vector)
		{
			setUniform(location, 2, 1, vector.coord);
		}

		virtual void setUniform(GLint location, const MDE::vec3& vector)
		{
			setUniform(location, 3, 1, vector.coord);
		}

		virtual void setUniform(GLint location, const MDE::vec4& vector)
		{
			setUniform(location, 4, 1, vector.coord);
		}

		virtual void setUniformMatrix(MDE::String name, const MDE::mat2& matrix)
		{
			setUniformMatrix(name, 2, 1, matrix.m);
		}

		virtual void setUniformMatrix(MDE::String name, const MDE::mat3& matrix)
		{
			setUniformMatrix(name, 3, 1, matrix.m);
		}

		virtual void setUniformMatrix(MDE::String name, const MDE::mat4& matrix)
		{
			setUniformMatrix(name, 4, 1, matrix.m);
		}

		virtual void setUniformMatrix(GLint location, const MDE::mat2& matrix)
		{
			setUniformMatrix(location, 2, 1, matrix.m);
		}

		virtual void setUniformMatrix(GLint location, const MDE::mat3& matrix)
		{
			setUniformMatrix(location, 3, 1, matrix.m);
		}

		virtual void setUniformMatrix(GLint location, const MDE::mat4& matrix)
		{
			setUniformMatrix(location, 4, 1, matrix.m);
		}

		virtual void setUniform(MDE::String name, int elementCount, const float* const scalars)
		{
			setUniform(name, 1, elementCount, scalars);
		}

		virtual void setUniform(MDE::String name, int elementCount, const MDE::vec2* const vectors)
		{
			setUniform(name, 2, elementCount, (float*)vectors);
		}

		virtual void setUniform(MDE::String name, int elementCount, const MDE::vec3* const vectors)
		{
			setUniform(name, 3, elementCount, (float*)vectors);
		}

		virtual void setUniform(MDE::String name, int elementCount, const MDE::vec4* const vectors)
		{
			setUniform(name, 4, elementCount, (float*)vectors);
		}

		virtual void setUniform(GLint location, int elementCount, const float* const scalars)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			glUniform1fv(location, elementCount, scalars);
		}

		virtual void setUniform(GLint location, int elementCount, const MDE::vec2* const vectors)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			glUniform2fv(location, elementCount, (float*)vectors);
		}

		virtual void setUniform(GLint location, int elementCount, const MDE::vec3* const vectors)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			glUniform3fv(location, elementCount, (float*)vectors);
		}

		virtual void setUniform(GLint location, int elementCount, const MDE::vec4* const vectors)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			glUniform4fv(location, elementCount, (float*)vectors);
		}

		virtual void setUniformMatrix(MDE::String name, int elementCount, const MDE::mat2* const matrices)
		{
			setUniformMatrix(name, 2, elementCount, (float*)matrices);
		}

		virtual void setUniformMatrix(MDE::String name, int elementCount, const MDE::mat3* const matrices)
		{
			setUniformMatrix(name, 3, elementCount, (float*)matrices);
		}

		virtual void setUniformMatrix(MDE::String name, int elementCount, const MDE::mat4* const matrices)
		{
			setUniformMatrix(name, 4, elementCount, (float*)matrices);
		}

		virtual void setUniformMatrix(GLint location, int elementCount, const MDE::mat2* const matrices)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			glUniformMatrix2fv(location, elementCount, GL_FALSE, (float*)matrices);
		}

		virtual void setUniformMatrix(GLint location, int elementCount, const MDE::mat3* const matrices)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			glUniformMatrix3fv(location, elementCount, GL_FALSE, (float*)matrices);
		}

		virtual void setUniformMatrix(GLint location, int elementCount, const MDE::mat4* const matrices)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			glUniformMatrix4fv(location, elementCount, GL_FALSE, (float*)matrices);
		}

		void setUniformSampler(MDE::String name, MDE::Texture* texture)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			GLint loc = glGetUniformLocation(nextProgram->getHandle(), name.getCharString());
			setUniformSampler(loc, texture);
		}

		void setUniformSampler(GLint loc, MDE::Texture* texture);

		void unApplyLastState();

		void applyNextState();

		void drawElements(GLenum primitiveType, unsigned int firstIndex, unsigned int primitiveCount, MDE::Buffer* ibuffer);

		void drawArrays(GLenum primitiveType, unsigned int firstVertex, unsigned int primitiveCount);

		virtual MDE::String getClassName()
		{
			return "Context (OpenGL20Context)";
		}
	};
}

#endif
