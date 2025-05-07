/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_LIGHT_ASSET_H_
#define _MDE_LIGHT_ASSET_H_


#include <mde/templates/array.h>
#include <mde/assets/attribute_container_asset.h>

namespace MDE
{
	class NodeAsset;

	/**
		Enum holding the type of a light
	*/
	enum LightType
	{
		AMBIENT = 0,
		POINT = 1,
		DIRECTIONAL = 2,
		SPOT = 3,
		MAX_LIGHT_TYPES
	};

	/**
		Represents a 3D-scene light object.
		@ingroup Assets
	*/
	
	class LightAsset: public AttributeContainerAsset
	{
	private:
		/**
			Pointer to the lights target node
		*/
		NodeAsset* targetNode;

		/*
			The light type
		*/
		LightType lightType;

		/**
			This class can not be instantiated directly, use create() instead
		*/
		LightAsset();
	
	protected:
		/**
			Default destructor
		*/
		virtual ~LightAsset();
	
	public:
		

		/**
			Creates a new LightAsset instance
			@return A new LightAsset instance
		*/
		static LightAsset* create();

		/**
			Sets the lights target node.
			@param targetNode Node to target (can be NULL).
		*/
		void setTargetNode(NodeAsset* targetNode);

		/**
			Returns the target node of the light
			@return The lights target node, NULL if the light has no target node
		*/
		NodeAsset* getTargetNode();

		/**
			Sets the type of the light
			@param l The new light type
			@see LightType
		*/
		void setLightType(LightType l);
		
		/**
			Returns the type of the light
			@return The type of the light
			@see LightType
		*/
		LightType getLightType();
		
		/* Inherited from Object */
		virtual String getClassName();

		/* Inherited from Asset */
		virtual Type getType();
	};
}


#endif //_MDE_LIGHT_ASSET_H_
