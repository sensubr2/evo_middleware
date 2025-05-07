/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_CAMERA_ASSET_H_
#define _MDE_CAMERA_ASSET_H_

#include <mde/assets/attribute.h>
#include <mde/templates/array.h>
#include <mde/assets/attribute_container_asset.h>


namespace MDE
{
	class NodeAsset;

	/**
		Represents a 3D-scene camera object.
		@ingroup Assets
	*/
	class CameraAsset: public AttributeContainerAsset
	{
		/**
			Private target node.
			Use setTargetNode() and getTargetNode() to access this field.
		*/
		NodeAsset* targetNode;

		/**
			Private constructor.
			Use create() to create an instance of this class.
		*/
		CameraAsset();
	protected:

		/**
			Protected destructor.
			Use release() to release this class.
		*/
		virtual ~CameraAsset();
	public:

		/**
			Creates a new CameraAsset instance.
			@return A new CameraAsset instance.
		*/
		static CameraAsset* create();

		/**
			Sets the target node for a camera. NULL is accepted.
			@param targetNode The node the camera should target.
		*/
		void setTargetNode(NodeAsset* targetNode);

		/**
			Returns a pointer to the cameras target node.
			@return A pointer to the cameras target node,  NULL if the camera has no target node
		*/
		NodeAsset* getTargetNode();

		/* Inherited from Asset */
		virtual Type getType();

		/* Inherited from Object */
		virtual String getClassName();
	};
}


#endif
