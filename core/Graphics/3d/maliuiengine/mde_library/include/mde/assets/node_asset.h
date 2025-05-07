/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_NODE_ASSET_H_
#define _MDE_NODE_ASSET_H_

#include <mde/templates/tree.h>
#include <mde/assets/asset.h>
#include <mde/assets/transformation.h>
#include <mde/assets/geometry_asset.h>
#include <mde/assets/light_asset.h>
#include <mde/assets/camera_asset.h>
#include <mde/assets/material_asset.h>

namespace MDE
{
	/**
		Associates a GeometryAsset with a MaterialAsset.
		This class is used by NodeAsset to represent a draw batch.
		@see NodeAsset
		@ingroup Assets
	*/
	class Batch
	{
	public:
		GeometryAsset* geometry;
		MaterialAsset* material;
	};

	/**
		Represents the assets of a node in an MBA scene graph.
		@ingroup Assets
	*/
	class NodeAsset: public Asset
	{
	private:
		/**
			Private, general conveniency pointer.
			Access using getUserPointer() and setUserPointer()
		*/
		void* userPointer;

		/**
			4x4 matrix, containing the nodes absolute transform.
		*/
		mat4 absoluteTransform;
		
		/**
			Array of batches that is contained in this node.
		*/
		Array<Batch> batches;
		
		/**
			Array of lights, that is being referenced by this node
		*/
		Array<LightAsset*> lights;
		
		/**
			Array of cameras, that is being referenced by this node
		*/
		Array<CameraAsset*> cameras;
		
		/**
			Array of transformations, that is being referenced by this node
		*/
		Array<Transformation*> transformations;
		
		/**
			This class can not be instantiated directly, use create() instead.
		*/
		NodeAsset();

	protected:
		/**
			Protected default constructor
		*/
		virtual ~NodeAsset();

	public:
		/**
			Creates a new NodeAsset instance.
			@return A pointer to a new NodeAsset instance.
		*/
		static NodeAsset* create();

		/**
			Adds a draw call batch to the node.
			The batch is created from the given parameters.
			@param geometry Pointer to the geometry the new batch will contain
			@param material Pointer to the geometry the new batch will contain
			@return The index of the inserted batch.
		*/
		unsigned int addBatch(GeometryAsset* geometry, MaterialAsset* material);
		
		/**
			Adds a light to the node.
			@param light Pointer to the light that will be added to the node
			@return The index of the inserted light.
		*/
		unsigned int addLight(LightAsset* light);
		
		/**
			Adds a camera to the node.
			@param camera Pointer to the camera that will be added to the node
			@return The index of the inserted camera.
		*/
		unsigned int addCamera(CameraAsset* camera);
		
		/**
			Adds a transformation to the node.
			@param transform Pointer to the transformation that will be added to the node
			@return The index of the inserted transformation.
		*/
		unsigned int addTransformation(Transformation* transform);

		/**
			Returns the number of batches contained in the node.
			@return The number of batches contained in the node
		*/
		unsigned int getBatchCount();
		
		/**
			Returns the number of lights referenced by the node.
			@return The number of lights referenced by the node
		*/
		unsigned int getLightCount();
		
		/**
			Returns the number of cameras referenced by the node.
			@return The number of cameras referenced by the node
		*/
		unsigned int getCameraCount();
		
		/**
			Returns the number of transformations referenced by the node.
			@return The number of transformations referenced by the node
		*/
		unsigned int getTransformationCount();
		
		/**
			Returns the batch located at the given index.
			@param index Index of the batch to retrive
			@return Pointer to the batch located at the given index, NULL if no batches are found on this index.
		*/
		Batch getBatch(unsigned int index);
		
		/**
			Returns the light located at the given index.
			@param index Index of the light to retrive
			@return Pointer to the light located at the given index, NULL if no lights are found on this index.
		*/
		LightAsset* getLight(unsigned int index);
		
		/**
			Returns the camera located at the given index.
			@param index Index of the camera to retrive
			@return Pointer to the camera located at the given index, NULL if no cameras are found on this index.
		*/
		CameraAsset* getCamera(unsigned int index);
		
		/**
			Returns the transformation located at the given index.
			@param index Index of the transformation to retrive
			@return Pointer to the transformation located at the given index, NULL if no transformation are found on this index.
		*/
		Transformation* getTransformation(unsigned int index);
		
		/**
			Returns the nodes user pointer.
			This pointer is a general purpose pointer contained in the node.
			It allows you to associate custom data with the node.
			@return The user pointer.
		*/
		void* getUserPointer();
		
		/**
			Sets the value of the user pointer.
			This pointer is not owned or managed by the node in any way.
			The user pointer is not deleted by the node when the node is deleted.
			@param ptr The new value of the user pointer.
		*/
		void setUserPointer(void* ptr);

		/**
			Samples the local transform at the given time, and returns the transformation.
			@param time The time the local transformation will be sampled at.
			@return the Sampled transformation.
		*/
		mat4 sampleLocalTransform(float time);
		
		/**
			Bonnie: To get the camera view matrix - -T x Rz(-theta) x Ry(-theta) x Rx (-theta)
		*/
		mat4 getCameraViewMatrix(float time);		
		
		/**
			Sets the absolute transform of the node.
			@param matrix The new absolute transform of the node.
		*/
		void setAbsoluteTransform(mat4 matrix);
		
		/**
			Retrieves the absolute transform of the node.
			The absolute transform is set using setAbsoluteTransform().
			@return The absolute transform of the node.
		*/
		mat4 getAbsoluteTransform();
		
		/**
			Extracts the position from the absolute transform.
			The absolute transform is set using setAbsoluteTransform().
			@return the absolute position of the node.
		*/
		vec3 getAbsolutePosition();
		
		/* Inherited from Asset */
		virtual Type getType();

		/* Inherited from Object */
		virtual String getClassName();
	};
}


#endif //_MDE_NODE_ASSET_H_

