/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_GEOMETRY_ASSET_H_
#define _MDE_GEOMETRY_ASSET_H_

#include <mde/templates/string.h>
#include <mde/assets/asset.h>
#include <mde/templates/array.h>
#include <mde/graphics/context.h>
#include <mde/graphics/buffer.h>

namespace MDE
{
	/**
		Represents a draw batch of indexed or unindexed geometry.
		A GeometryAsset associates a context, vertex buffers, a vertex 
		declaration, index buffer and a primitive type.	GeometryAssets belongs
		to a specific context and can be drawn directly using the draw() 
		method.	MBA files can contain several GeometryAssets. See MBALoader.
		When drawn, the vertex buffers are bound to the the streams 
		corresponding to their index in the	array of vertex buffers, the vertex
		declaration is applied, and the given primitive type is set.
		If an index buffer is present, drawElements() will be called on the 
		associated context. If no vertex buffer is applied, drawArrays() will be
		used.
		@ingroup Assets
	*/
	class GeometryAsset : public Asset
	{
	private:
		/**
			Pointer to the context the geometry belongs to.
		*/
		Context* context;

		/**
			Primitive type enum.
			Use getPrimitiveType() to retrieve this enum.
		*/
		GLenum primitiveType;
		
		/**
			Array containing pointers to all vertex buffers used by the geometry.
			Use getVertexBufferArray() to access this array.
		*/
		Array<Buffer*> vertexBuffers;
		
		/**
			Pointer to the index buffer used by the geometry (can be NULL)
			Use getIndexBuffer() and setIndexBuffer() to access this pointer.
		*/
		Buffer* indexBuffer;
		
		/**
			Pointer to the vertex declaration used by the geometry.
			Use getVertexDeclaration() and setVertexDeclaration() to access this 
			pointer.
		*/
		VertexDeclaration* vertexDeclaration;
		
		/**
			Number of vertices in the geometry
			Use getVertexCount() and setVertexCount to access this value.
		*/
		unsigned int vertexCount;
		
		/**
			Number of primitives in the geometry.
			Use getPrimitiveCount() and setPrimitiveCount() to access this value.
		*/
		unsigned int primitiveCount;

		/**
			Map describing how each attribute should be scaled
			Use getScaleBySemantic() to access this value.
		*/
		Map<Semantic, vec4> attributeScales;

		/**
			Map describing how each attribute should be biased
		*/
		Map<Semantic, vec4> attributeBias;
		
		/**
			Private constructor.
			Use create() to create this class.
			@param context The Context the geometry is associated with. Must be valid.
			@param vbos An array of vertex buffers which contains the vertex data of the geometry. The array is copied.
			@param ibo An optional index buffer. If not supplied, non-indexed drawing is assumed. Can be NULL.
			@param vdecl A vertex declaration which describes the input layout for the vertex buffers. Must be valui.
			@param vertexCount The number of vertices the vertex buffers represent. This is one greater than the highes index allowed to be used.
			@param primitiveCount The number of primitives to draw when the geometry is drawn.
			@param primitiveType The type of primitive the geometry consists of.
		*/
		GeometryAsset(Context *context, Array<Buffer*>&vbos, Buffer *ibo,
			VertexDeclaration* vdecl, unsigned int vertexCount, unsigned int primitiveCount,
			GLenum primitiveType);

	protected:
		/**
			Protected destructor.
			Use release() to release this class.
		*/
		virtual ~GeometryAsset();		
	
	public:
		/*
			Creates a new GeometryAsset instance.
			The vertex buffer array must support the provided vertex declaration.
			@param context The Context the geometry is associated with. Must be valid.
			@param vbos An array of vertex buffers which contains the vertex data of the geometry. The array is copied.
			@param ibo An optional index buffer. If not supplied, non-indexed drawing is assumed. Can be NULL.
			@param vdecl A vertex declaration which describes the input layout for the vertex buffers. Must be valid.
			@param vertexCount The number of vertices the vertex buffers represent. This is one greater than the highes index allowed to be used.
			@param primitiveCount The number of primitives to draw when the geometry is drawn.
			@param primitiveType The type of primitive the geometry consists of.
			@throws Exception If any parameter was invalid.
		*/
		static GeometryAsset* create(
			Context* context, Array<Buffer*>& vbos, Buffer* ibo, VertexDeclaration* vdecl, 
			unsigned int vertexCount, unsigned int primitiveCount, GLenum primitiveType);

		/*
			Creates a new GeometryAsset instance.
			The vertex buffer array must support the provided vertex declaration.
			@param context The Context the geometry is associated with. Must be valid.
			@param vbos An array of vertex buffers which contains the vertex data of the geometry. The array is copied.
			@param ibo An optional index buffer. If not supplied, non-indexed drawing is assumed. Can be NULL.
			@param vdecl A vertex declaration which describes the input layout for the vertex buffers. Must be valud.
			@param attributeScales The scales for each attribute type. Each attribute with the given semantic is
			       be multiplied by this value.
			@param attributeBias The biases for each attribute type. Each attribute with the given semantic is
				   incremented by this value after they have been scaled.
			@param vertexCount The number of vertices the vertex buffers represent. This is one greater than the highes index allowed to be used.
			@param primitiveCount The number of primitives to draw when the geometry is drawn.
			@throws Exception If any parameter was invalid.
		*/
		static GeometryAsset* create(
			Context* context, Array<Buffer*>& vbos, Buffer* ibo, VertexDeclaration* vdecl, 
			Map<Semantic, vec4>& attributeScales, Map<Semantic, vec4>& attributeBias,  
			unsigned int vertexCount, unsigned int primitiveCount, GLenum primitiveType);

		/**
			Retrieves the scale for the given semantic.
			
			@param sem The semantic to retrieve the scale for.
			@return The scale for the given semantic.
		 */
		vec4 getScaleBySemantic(Semantic sem);
		
		/**
			Retrieves the bias for the given semantic.

			@param sem The semantic to retrieve the bias for.
			@return The bias for the given semantic.
		*/
		vec4 getBiasBySemantic(Semantic sem);

		/* Inherited from Asset */
		virtual Type getType();
		
		/**
			Returns the number of vertex buffer slots the geometry has.
			@return the number of vertex buffer slots the geometry has.
		*/
		unsigned int getVertexBufferCount();
		
		/**
			Resizes the number of vertex buffer slots the geometry has.
			If the new count is smaller than the current count, some vertex buffers might be dropped from the geometry.
			@param count
		*/
		void setVertexBufferCount(unsigned int count);

		/**
			Returns one of the vertex buffers the geometry uses.
			@param index Index of the vertex buffer slot to retrieve.
			@return The requested vertex buffer.
			@throws Exception if the index is out of bounds.
		*/
		Buffer* getVertexBuffer(unsigned int index);

		/**
			Sets or replaces one of the vertex buffers the geometry uses.
			@param index Index of the vertex buffer slot to set or replace.
			@param vbo The vertex buffer to insert int the slot.
		*/
		void setVertexBuffer(unsigned int index, Buffer* vbo);

		/**
			Returns the index buffer of the geometry.
			@return the index buffer of the geometry, or NULL if none is set.
		*/
		Buffer* getIndexBuffer();

		/**
			Sets or removes the index buffer of the geometry.
			@param buffer The buffer to associate with the geometry, or NULL if non-indexed drawing is intended.
		*/
		void setIndexBuffer(Buffer* buffer);

		/**
			Returns the vertex count of the geometry.
			@return the vertex count of the geometry.
		*/
		unsigned int getVertexCount() const;

		/**
			Sets the vertex count of the geometry.
			@param The number of vertices the geometry contains. 
		*/
		void setVertexCount(unsigned int count);

		/**
			Returns the vertex declaration of the geometry.
			@return the vertex declaration of the geometry.
		*/
		VertexDeclaration* getVertexDeclaration();

		/**
			Sets the vertex declaration of the geometry.
			@param vdecl The new vertex declaration of the geometry.
		*/
		void setVertexDeclaration(VertexDeclaration* vdecl);

		/**
			Returns the primitive count of the geometry.
			@return the primitive count of the geometry.
		*/
		unsigned int getPrimitiveCount() const;

		/**
			Sets the primitive count of the geometry.
			@param count The number of primitives the geometry contains.
		*/
		void setPrimitiveCount(unsigned int count);

		/**
			Returns the primitive type of the geometry.
			@return the primitive type of the geometry.
		*/
		GLenum getPrimitiveType() const;

		/**
			Sets the primitive type of the geometry.
			@param primitiveType The primitive type the geometry consists of.
		*/
		void setPrimitiveType(GLenum primitiveType);

		/* Inherited from Object */
		virtual String getClassName();

		/**
			Draws the geometry through the current Context.
			When drawn, the vertex buffers are bound to the the streams corresponding to their index in the
			array of vertex buffers, the vertex declaration is applied, and the given primitive type is set.
			If an index buffer is present, drawElements() will be called on the associated context. If no vertex 
			buffer is applied, drawArrays() will be	used. 
		*/
		void draw();
	};
}

#endif //_MDE_GEOMETRY_ASSET_H_
