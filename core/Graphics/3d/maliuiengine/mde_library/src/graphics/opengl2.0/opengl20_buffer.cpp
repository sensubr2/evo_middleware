/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "opengl20_buffer.h"

namespace MDEImpl
{
	OpenGL20VertexDeclaration::OpenGL20VertexDeclaration(MDE::VertexElement* elements, unsigned int count)
	{
		bool correctElementCount = ((count <= 16) && (count >= 1));
		MDE_CHECK(correctElementCount, "Too many or too few elements (min 1, max 16");
		MDE_CHECK(elements, "Elements was NULL");

		for(unsigned int i = 0; i < count; i++)
		{
			MDE_CHECK((unsigned int)elements[i].semantic < (unsigned int) MDE::MAX_SEMANTICS, "Wrong semantic.");

			GLenum type = elements[i].type;
			switch (type)
			{
			case GL_BYTE: break;
			case GL_SHORT: break;
			case GL_FIXED: break;
			case GL_FLOAT: break;
			case GL_UNSIGNED_BYTE: break;
			default: MDE_GENERAL_ERROR("Invalid data type in vertex declaration element");
			}

			if (elements[i].components > 4) MDE_GENERAL_ERROR("A vertex element can not have more than 4 components");
			if (elements[i].stream > 15) MDE_GENERAL_ERROR("Stream index out of bounds in vertex element");
		}

		this->elements = new MDE::VertexElement[count];
		MDE_CHECK(NULL != this->elements, "Out of memory when allocating memory for vertex elements");

		for (unsigned int i = 0; i < count; i++) this->elements[i] = elements[i];
		this->count = count;
	}

	OpenGL20VertexDeclaration::~OpenGL20VertexDeclaration()
	{
		delete [] elements;
	}

	MDE::VertexElement& OpenGL20VertexDeclaration::getElement(int index)
	{
		return elements[index];
	}
	
	unsigned int OpenGL20VertexDeclaration::getElementCount()
	{
		return count;
	}	

	MDE::String OpenGL20VertexDeclaration::getClassName()
	{
		return "VertexDeclaration (OpenGL20VertexDeclaration)";
	}

	OpenGL20Buffer::OpenGL20Buffer(GLenum target, unsigned int sizeInBytes, unsigned int stride)
	{
		MDE_CHECK(stride > 0, "Stride can not be 0");
		MDE_CHECK((target==GL_ARRAY_BUFFER)||(target==GL_ELEMENT_ARRAY_BUFFER), "Invalid target");
		MDE_CHECK(sizeInBytes, "Can not create a buffer of size 0");

		if (target == GL_ELEMENT_ARRAY_BUFFER)
		{
			switch (stride)
			{
			case 1: break;
			case 2: break;
			default: MDE_GENERAL_ERROR("Invalid stride for GL_ELEMENT_ARRAY_BUFFER. Must be 1, 2.");
			}
		}
		
		glGenBuffers(1, &handle);
		glBindBuffer(target, handle);
		glBufferData(target, sizeInBytes, NULL, GL_STATIC_DRAW); 
		MDE_CHECK_GL_ERROR
		this->sizeInBytes = sizeInBytes;
		this->stride = stride;
		this->target = target;
	}

	OpenGL20Buffer::~OpenGL20Buffer()
	{
		glDeleteBuffers(1, &handle);
		MDE_CHECK_GL_ERROR
	}

	GLuint OpenGL20Buffer::getHandle()
	{
		return handle;
	}
	
	unsigned int OpenGL20Buffer::getStride()
	{
		return stride;
	}

	unsigned int OpenGL20Buffer::getSizeInBytes()
	{
		return sizeInBytes;
	}

	void OpenGL20Buffer::setData(unsigned int firstByte, unsigned int byteCount, void* data)
	{
		MDE_CHECK_GL_ERROR
		MDE_CHECK(data, "data was NULL");
		glBindBuffer(target, handle);
		if ((firstByte == 0)&&(byteCount == sizeInBytes))
		{
			glBufferData(target, sizeInBytes, data, GL_STATIC_DRAW);
		}
		else
		{
			glBufferSubData(target, firstByte, byteCount, data);
		}
		MDE_CHECK_GL_ERROR
	}

	GLenum OpenGL20Buffer::getTarget()
	{
		return target;
	}

	MDE::String OpenGL20Buffer::getClassName()
	{
		return "Buffer (OpenGL20Buffer)";
	}

}
