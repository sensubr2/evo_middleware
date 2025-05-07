/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/geometry_asset.h>
#include <stdio.h>

namespace MDE
{
	GeometryAsset::GeometryAsset(Context *context, Array<Buffer*>&vbos, Buffer *ibo,
		VertexDeclaration* vdecl, unsigned int vertexCount, unsigned int primitiveCount,
		GLenum primitiveType)
	: context(context),
	  primitiveType(primitiveType),
	  vertexBuffers(vbos.getSize()),
	  indexBuffer(ibo),
	  vertexDeclaration(vdecl),
	  vertexCount(vertexCount),
	  primitiveCount(primitiveCount)
	{
		context->addRef();
		vertexDeclaration->addRef();
		if (NULL != indexBuffer) indexBuffer->addRef();

		// copy all vertex buffer pointers
		for (unsigned int i = 0; i < vbos.getSize(); i++)
		{
			MDE_CHECK(vbos[i], "a vertex buffer was NULL");
			vertexBuffers[i] = vbos[i];
			vertexBuffers[i]->addRef();
		}
	}

	GeometryAsset::~GeometryAsset()
	{
		for (unsigned int i = 0; i < vertexBuffers.getSize(); i++)
		{
			vertexBuffers[i]->release();
		}
		if (NULL != indexBuffer) indexBuffer->release();

		vertexDeclaration->release();
		context->release();
	}

	GeometryAsset* GeometryAsset::create(
		Context* context, Array<Buffer*>& vbos, Buffer* ibo, VertexDeclaration* vdecl,
		unsigned int vertexCount, unsigned int primitiveCount, GLenum primitiveType)
	{
		MDE_CHECK(context, "context was NULL");
		MDE_CHECK(vdecl, "vdecl was NULL");

		return new GeometryAsset(context, vbos, ibo, vdecl, vertexCount, primitiveCount, primitiveType);
	}

	GeometryAsset* GeometryAsset::create(
		Context* context, Array<Buffer*>& vbos, Buffer* ibo,
		VertexDeclaration* vdecl, Map<Semantic, vec4>& attributeScales,
		Map<Semantic, vec4>& attributeBias,  unsigned int vertexCount,
		unsigned int primitiveCount, GLenum primitiveType)
	{
		GeometryAsset* geom = create(context, vbos, ibo, vdecl, vertexCount, primitiveCount, primitiveType);
		for (unsigned int i = 0; i < attributeScales.keys.getSize(); i++)
		{
			geom->attributeScales[attributeScales.keys[i]] = attributeScales.values[i];
		}

		for (unsigned int i = 0; i < attributeBias.keys.getSize(); i++)
		{
			geom->attributeBias[attributeBias.keys[i]] = attributeBias.values[i];
		}
		return geom;
	}


	vec4 GeometryAsset::getScaleBySemantic(Semantic sem)
	{
		if (attributeScales.containsKey(sem)) return attributeScales[sem];
		else return vec4(0.0f, 0.0f, 0.0f, 0.0f);
	}

	vec4 GeometryAsset::getBiasBySemantic(Semantic sem)
	{
		if (attributeBias.containsKey(sem)) return attributeBias[sem];
		else return vec4(0.0f, 0.0f, 0.0f, 0.0f);
	}

	Asset::Type GeometryAsset::getType()
	{
		return Asset::TYPE_GEOMETRY;
	}

	unsigned int GeometryAsset::getVertexBufferCount()
	{
		return vertexBuffers.getSize();
	}

	void GeometryAsset::setVertexBufferCount(unsigned int count)
	{
		int oldSize = vertexBuffers.getSize();
		for (unsigned int i = count; i < vertexBuffers.getSize(); i++)
		{
			if (vertexBuffers[i]) vertexBuffers[i]->release();
		}
		vertexBuffers.resize(count);
		for (unsigned int i = oldSize; i < count; i++) vertexBuffers[i] = NULL;
	}

	Buffer* GeometryAsset::getVertexBuffer(unsigned int index)
	{
		MDE_CHECK(index < vertexBuffers.getSize(), "index out of bounds");
		return vertexBuffers[index];
	}

	void GeometryAsset::setVertexBuffer(unsigned int index, Buffer* vbo)
	{
		MDE_CHECK(index < vertexBuffers.getSize(), "index out of bounds");
		MDE_CHECK(vbo, "vbo was NULL");
		if (vertexBuffers[index]) vertexBuffers[index]->release();
		vertexBuffers[index] = vbo;
		if (vbo) vbo->addRef();
	}

	Buffer* GeometryAsset::getIndexBuffer()
	{
		return indexBuffer;
	}

	void GeometryAsset::setIndexBuffer(Buffer* buffer)
	{
		if (indexBuffer) indexBuffer->release();
		indexBuffer = buffer;
		if (indexBuffer) indexBuffer->addRef();
	}

	unsigned int GeometryAsset::getVertexCount() const
	{
		return vertexCount;
	}

	void GeometryAsset::setVertexCount(unsigned int count)
	{
		vertexCount = count;
	}

	VertexDeclaration* GeometryAsset::getVertexDeclaration()
	{
		return vertexDeclaration;
	}

	void GeometryAsset::setVertexDeclaration(VertexDeclaration* vdecl)
	{
		MDE_CHECK(vdecl, "vdecl was NULL");
		if (vertexDeclaration) vertexDeclaration->release();
		vertexDeclaration = vdecl;
		if (vertexDeclaration) vertexDeclaration->addRef();
	}

	unsigned int GeometryAsset::getPrimitiveCount() const
	{
		return primitiveCount;
	}

	void GeometryAsset::setPrimitiveCount(unsigned int count)
	{
		primitiveCount = count;
	}

	GLenum GeometryAsset::getPrimitiveType() const
	{
		return primitiveType;
	}

	void GeometryAsset::setPrimitiveType(GLenum primType)
	{
		primitiveType = primType;
	}

	String GeometryAsset::getClassName()
	{
		return "GeometryAsset";
	}

	void GeometryAsset::draw()
	{
		for (unsigned int i = 0; i < vertexBuffers.getSize(); i++)
		{
			if (vertexBuffers[i]) context->setVertexBuffer(i, vertexBuffers[i]);
		}
		if (vertexDeclaration) context->setVertexDeclaration(vertexDeclaration);
		if (indexBuffer) context->drawElements(primitiveType, 0, primitiveCount, indexBuffer);
		else context->drawArrays(primitiveType, 0, primitiveCount);
	}
}
