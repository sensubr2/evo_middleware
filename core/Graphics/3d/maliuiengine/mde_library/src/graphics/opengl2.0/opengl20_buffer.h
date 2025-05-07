/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_OPENGL20_VERTEX_BUFFER_H_
#define _MDE_OPENGL20_VERTEX_BUFFER_H_

#include <mde/system/object.h>
#include <mde/graphics/buffer.h>
#include <mde/graphics/context.h>

namespace MDEImpl
{
	/*
		This class implements the interface specified in MDE::VertexDeclaration,
		see the corresponding documentation for details.
	*/
	class OpenGL20VertexDeclaration: public MDE::VertexDeclaration
	{
		MDE::VertexElement* elements;
		unsigned int count;
	protected:
		~OpenGL20VertexDeclaration();
	public:
		OpenGL20VertexDeclaration(MDE::VertexElement* elements, unsigned int count);
		virtual MDE::VertexElement& getElement(int index);
		unsigned int getElementCount();		
		virtual MDE::String getClassName();
	};

	/*
		This class implements the interface specified in MDE::Buffer,
		see the corresponding documentation for details.
	*/
	class OpenGL20Buffer: public MDE::Buffer
	{
		GLenum target;
		GLuint handle;
		GLuint sizeInBytes;
		GLuint stride;
	protected:
		~OpenGL20Buffer();
	public:
		OpenGL20Buffer(GLenum target, unsigned int sizeInBytes, unsigned int stride);
		virtual GLuint getHandle();
		virtual unsigned int getStride();
		virtual unsigned int getSizeInBytes();
		virtual void setData(unsigned int firstByte, unsigned int byteCount, void* data);
		virtual GLenum getTarget();
		virtual MDE::String getClassName();
	};
}

#endif //_MDE_OPENGL20_VERTEX_BUFFER_H_
