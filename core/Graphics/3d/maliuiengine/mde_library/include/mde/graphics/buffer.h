/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_VERTEX_BUFFER_H_
#define _MDE_VERTEX_BUFFER_H_

#include <mde/system/object.h>
#include <mde/platform.h>

namespace MDE
{
	/**
		Enumeration of the MBA standard vertex attribute semantics.
		@see VertexElement
		@ingroup Graphics
	*/
	enum Semantic
	{
		POSITION	= 0,	
		NORMAL		= 1,	
		BINORMAL	= 2,	
		TANGENT		= 3,
		TEXCOORD0	= 4,	
		TEXCOORD1	= 5,	
		TEXCOORD2	= 6,	
		TEXCOORD3	= 7,
		TEXCOORD4	= 8,	
		TEXCOORD5	= 9,	
		TEXCOORD6	= 10,	
		TEXCOORD7	= 11,
		COLOR		= 12,	
		BLENDINDICES= 13,	
		BLENDWEIGHTS= 14,	
		ATTR0		= 16,	
		ATTR1		= 17,	
		ATTR2		= 18,	
		ATTR3		= 19, 
		ATTR4		= 20,	
		ATTR5		= 21,	
		ATTR6		= 22,	
		ATTR7		= 23, 
		ATTR8		= 24,	
		ATTR9		= 25,	
		ATTR10		= 26,	
		ATTR11		= 27,
		ATTR12		= 28,	
		ATTR13		= 29,	
		ATTR14		= 30,	
		ATTR15		= 31,
		MAX_SEMANTICS
	};

	/**
		Describes a vertex attribute in a vertex declaration. This is a interface,
		and is inherited by a system specific implementation such as OpenGL20VertexDeclaration.
		@code
			// This creates a vertex element for {float POSITION[3]; char TEXCOORD[2]} 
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
		@endcode
		@ingroup Graphics
	*/
	class VertexElement
	{
	public:
		Semantic semantic;
		GLenum type;
		unsigned int components;
		unsigned int offset;
		unsigned int stream;
		bool normalize;
	};

	/**
		Specifies how data should be read from the active vertex buffers during a draw call.
		Vertex declarations are created using Context::createVertexDeclaration from a set of VertexElement
		descriptors. This class is implemented by each platform specific implementation.
		@see VertexElement
		@see Context::createVertexDeclaration
		@ingroup Graphics
	*/
	class VertexDeclaration: public Object
	{
	protected:
		virtual ~VertexDeclaration() {}
	public:
		virtual VertexElement& getElement(int index) = 0;
		
	};

	/**
		Represents a vertex or index buffer object managed by the GL driver or demo engine.
		This class gives a GL-api independent interface to buffer objects. Buffers are created using
		Context::createBuffer().
		@see Context::createBuffer()
		@ingroup Graphics
	*/
	class Buffer: public Object
	{
	protected:
		/**
			Empty, virtual destructor
		*/
		virtual ~Buffer() {}

	public:
		/**
			Returns the handle of the buffer.
			@return The handle of the buffer.
		*/
		virtual GLuint getHandle() = 0;

		/**
			Copies data to the buffer.
			@param firstByte The first byte to copy.
			@param byteCount Number of bytes to copy.
			@param data The data buffer to copy from.
		*/
		virtual void setData(unsigned int firstByte, unsigned int byteCount, void* data) = 0;

		/**
			Returns the stride of the buffer in bytes.
			@return The stride of the buffer in bytes.
		*/
		virtual unsigned int getStride() = 0;

		/**
			Returns the size of the buffer in bytes.
			@return The size of the buffer in bytes.
		*/
		virtual unsigned int getSizeInBytes() = 0;

		/**
			Returns the buffer target.
			Can be GL_ARRAY_BUFFER (vertex buffer) or GL_ELEMENT_ARRAY_BUFFER (index buffer).
			@return the buffer target.
		*/
		virtual GLenum getTarget() = 0;
	};
}


#endif //_MDE_VERTEX_BUFFER_H_
