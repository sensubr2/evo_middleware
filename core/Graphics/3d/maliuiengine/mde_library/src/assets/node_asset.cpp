/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <stdio.h>
#include <mde/assets/node_asset.h>

namespace MDE
{
	NodeAsset::NodeAsset()
	{
		absoluteTransform = mat4::identity();
		userPointer = NULL;
	}

	NodeAsset::~NodeAsset()
	{
		for (unsigned int i = 0; i < batches.getSize(); i++)
		{
			batches[i].geometry->release();
			batches[i].material->release();
		}
		for (unsigned int i = 0; i < lights.getSize(); i++) lights[i]->release();
		for (unsigned int i = 0; i < cameras.getSize(); i++) cameras[i]->release();
		for (unsigned int i = 0; i < transformations.getSize(); i++) transformations[i]->release();
	}

	NodeAsset* NodeAsset::create()
	{
		return new NodeAsset();
	}

	unsigned int NodeAsset::addBatch(GeometryAsset* geometry, MaterialAsset* material)
	{
		MDE_CHECK(geometry, "geometry was NULL");
		MDE_CHECK(material, "material was NULL");
		Batch b;
		b.geometry = geometry;
		b.material = material;
		unsigned int i = batches.add(b);
		geometry->addRef();
		material->addRef();
		return i;
	}

	unsigned int NodeAsset::addLight(LightAsset* light)
	{
		MDE_CHECK(light, "light was NULL");
		unsigned int i = lights.add(light);
		light->addRef();
		return i;
	}

	unsigned int NodeAsset::addCamera(CameraAsset* camera)
	{
		MDE_CHECK(camera, "light was NULL");
		unsigned int i = cameras.add(camera);
		camera->addRef();
		return i;
	}

	unsigned int NodeAsset::addTransformation(Transformation* transform)
	{
		MDE_CHECK(transform, "transformation was NULL");
		unsigned int i = transformations.add(transform);
		transform->addRef();
		return i;
	}


	unsigned int NodeAsset::getBatchCount()
	{
		return batches.getSize();
	}

	unsigned int NodeAsset::getLightCount()
	{
		return lights.getSize();
	}

	unsigned int NodeAsset::getCameraCount()
	{
		return cameras.getSize();
	}
	
	Batch NodeAsset::getBatch(unsigned int index)
	{
		return batches[index];
	}

	LightAsset* NodeAsset::getLight(unsigned int index)
	{
		return lights[index];
	}

	CameraAsset* NodeAsset::getCamera(unsigned int index)
	{
		return cameras[index];
	}

	unsigned int NodeAsset::getTransformationCount()
	{
		return transformations.getSize();
	}

	Transformation* NodeAsset::getTransformation(unsigned int index)
	{
		return transformations[index];
	}


	void* NodeAsset::getUserPointer()
	{
		return userPointer;
	}

	void NodeAsset::setUserPointer(void* ptr)
	{
		this->userPointer = ptr;
	}

	mat4 NodeAsset::sampleLocalTransform(float time)
	{
    //printf("NodeAsset::sampleLocalTransform\n");
		mat4 r = mat4::identity();
		for (unsigned int i = 0; i < transformations.getSize(); i++)
		{
			r *= transformations[i]->sample(time);
		}
		return r;
	}

	/**
	Bonnie: To get the camera view matrix - -T x Rz(-theta) x Ry(-theta) x Rx (-theta)
	*/
	mat4 NodeAsset::getCameraViewMatrix(float time)
	{
    //printf("NodeAsset::sampleLocalTransform\n");
		mat4 r = mat4::identity();
		for (unsigned int i = 0; i < transformations.getSize(); i++)
		{
			r = transformations[i]->getViewMat(time) * r;
		}
		return r;
	}

	void NodeAsset::setAbsoluteTransform(mat4 matrix)
	{
		absoluteTransform = matrix;
	}

	mat4 NodeAsset::getAbsoluteTransform()
	{
		return absoluteTransform;
	}

	vec3 NodeAsset::getAbsolutePosition()
	{
		return vec3(absoluteTransform[12], absoluteTransform[13], absoluteTransform[14]);
	}

	Asset::Type NodeAsset::getType()
	{
		return Asset::TYPE_NODE;
	}

	String NodeAsset::getClassName()
	{
		return "NodeAsset";
	}
}
