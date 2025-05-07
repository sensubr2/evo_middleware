/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "opengl20_context.h"

#include "opengl20_buffer.h"
#include "opengl20_program.h"

namespace MDEImpl
{
	
		void OpenGL20Context::setUniformSampler(GLint loc, MDE::Texture* texture)
		{
			MDE_CHECK(nextProgram, "Attempting to set a uniform before a program is set active.");
			if (loc == -1) return;
			for (unsigned int i = 0; i < nextProgram->getSamplerCount(); i++)
			{
				if (nextProgram->getSamplerLocation(i) == loc)
				{
					glActiveTexture(GL_TEXTURE0+i);
					glBindTexture(texture->getTarget(), texture->getHandle());
					glUniform1i(loc, i);
					return;
				}
			}
			MDE_CHECK_GL_ERROR
		}

		void OpenGL20Context::unApplyLastState()
		{
			if (currentVertexDeclaration && currentProgram)
			{
				for (unsigned int i = 0; i < currentVertexDeclaration->getElementCount(); i++)
				{
					MDE::Semantic semantic = currentVertexDeclaration->getElement(i).semantic;
					GLint location = currentProgram->getAttribLocation(semantic);
					if (location != -1)	glDisableVertexAttribArray(location);
				}
			}
		}

		void OpenGL20Context::applyNextState()
		{
			if ((currentVertexDeclaration != nextVertexDeclaration)||(vertexBuffersChanged)) unApplyLastState();
			else if (currentProgram != nextProgram) unApplyLastState();

			if (currentVertexDeclaration) currentVertexDeclaration->release();
			currentVertexDeclaration = nextVertexDeclaration;
			currentVertexDeclaration->addRef();

			if (currentProgram) currentProgram->release();
			currentProgram = nextProgram;
			currentProgram->addRef();

			for (unsigned int i = 0; i < currentVertexDeclaration->getElementCount(); i++)
			{
				MDE::VertexElement& elm = currentVertexDeclaration->getElement(i);
				GLint location = currentProgram->getAttribLocation(elm.semantic);
				if (location != -1)
				{
					glEnableVertexAttribArray(location);
					MDE::Buffer* vertexBuffer = vertexBuffers[elm.stream];
					glBindBuffer(vertexBuffer->getTarget(), vertexBuffer->getHandle());
					GLuint normalize = GL_FALSE;
					if (elm.normalize) normalize = GL_TRUE;
					glVertexAttribPointer(location, elm.components, elm.type, normalize, vertexBuffer->getStride(), (char*)(long long)elm.offset);  
				}
			}
			
			vertexBuffersChanged = false;
		}

		void OpenGL20Context::drawElements(GLenum primitiveType, unsigned int firstIndex, unsigned int primitiveCount, MDE::Buffer* ibuffer)
		{
			MDE_DEBUG_ASSERT(nextProgram, "Context::drawArrays(): No program set");
			MDE_DEBUG_ASSERT(nextVertexDeclaration, "Context::drawArrays(): No vertex declaration set");
			MDE_DEBUG_ASSERT(ibuffer, "Context::drawArrays(): Index buffer was NULL");
			MDE_DEBUG_ASSERT(ibuffer->getTarget() == GL_ELEMENT_ARRAY_BUFFER, "Context::drawElements(): Invalid index buffer type");		
			MDE_CHECK_GL_ERROR
			applyNextState();
			MDE_CHECK_GL_ERROR
			glBindBuffer(ibuffer->getTarget(), ibuffer->getHandle());
			MDE_CHECK_GL_ERROR
			int vertexCount = 0;

			switch (primitiveType)
			{
			case GL_POINTS: vertexCount = primitiveCount; break;
			case GL_LINES: vertexCount = primitiveCount*2; break;
			case GL_LINE_STRIP: vertexCount = primitiveCount+1; break;
			case GL_LINE_LOOP: vertexCount = primitiveCount; break;
			case GL_TRIANGLES: vertexCount = primitiveCount*3; break;
			case GL_TRIANGLE_STRIP: vertexCount = primitiveCount+2; break;
			case GL_TRIANGLE_FAN: vertexCount = primitiveCount+2; break;
			default:
				MDE_GENERAL_ERROR("Context::drawElements(): Invalid primitive type"); break;
			}

			GLenum indexType = GL_UNSIGNED_BYTE;
			switch (ibuffer->getStride())
			{
			case 1: indexType = GL_UNSIGNED_BYTE; break;
			case 2: indexType = GL_UNSIGNED_SHORT; break;
			case 4: indexType = GL_UNSIGNED_INT; break;
			}
			
			glDrawElements(primitiveType, vertexCount, indexType, (void*)(long long)(ibuffer->getStride()*firstIndex)); 
			MDE_CHECK_GL_ERROR
			glBindBuffer(ibuffer->getTarget(), 0);
			MDE_CHECK_GL_ERROR
		}

		void OpenGL20Context::drawArrays(GLenum primitiveType, unsigned int firstVertex, unsigned int primitiveCount)
		{
			MDE_DEBUG_ASSERT(nextProgram, "Context::drawArrays(): No program set");
			MDE_DEBUG_ASSERT(nextVertexDeclaration, "Context::drawArrays(): No vertex declaration set");
			applyNextState();
			int vertexCount = 0;
			switch (primitiveType)
			{
			case GL_POINTS: vertexCount = primitiveCount; break;
			case GL_LINES: vertexCount = primitiveCount*2; break;
			case GL_LINE_STRIP: vertexCount = primitiveCount+1; break;
			case GL_LINE_LOOP: vertexCount = primitiveCount; break;
			case GL_TRIANGLES: vertexCount = primitiveCount*3; break;
			case GL_TRIANGLE_STRIP: vertexCount = primitiveCount+2; break;
			case GL_TRIANGLE_FAN: vertexCount = primitiveCount+2; break;
			default:
				MDE_GENERAL_ERROR("Context::drawElements(): Invalid primitive type"); break;
			}
			glDrawArrays(primitiveType, firstVertex, vertexCount);
			MDE_CHECK_GL_ERROR
		}

}
