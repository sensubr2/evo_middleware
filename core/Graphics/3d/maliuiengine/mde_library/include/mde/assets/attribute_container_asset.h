/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_ATTRIBUTE_CONTAINER_ASSET_H_
#define _MDE_ATTRIBUTE_CONTAINER_ASSET_H_

#include <mde/assets/attribute.h>
#include <mde/assets/asset.h>
#include <mde/templates/array.h>

namespace MDE
{
	/**
		Base class for all assets with Attributes.
		All Asset types which contains assets should inherit this class, as it gives
		an unified interface for accessing attributes.
		@ingroup Assets
	*/
	class AttributeContainerAsset: public Asset
	{
		/**
			Private array of attributes.
			Use getAttribute() and addAttribute() to access this array.
		*/
		Array<Attribute* > attributes;

	protected:
		/**
			Protected destructor.
			Use release() to release this class.
		*/
		virtual ~AttributeContainerAsset();

	public:
		/**
			Adds an attribute to the assets.
			@param attr Attribute to add. Must be valid.
		*/
		int addAttribute(Attribute* attr);

		/**
			Retrieves an attribute by its index.
			@param index Index of the attribute to retrieve.
			@return Pointer to the attribute of the requested index.
			@throws Exception If the index is out of bounds
			@see getAttributeCount()
		*/
		Attribute* getAttribute(unsigned int index);

		/**
			Retrieves an attribute by its name or semantic.
			@param name Name or semantic of the attribute to retrieve.
			@return Pointer to the attribute of the given name or semantic, or NULL if not available.
		*/
		Attribute* getAttribute(String name);

		/**
			Returns the number of attributes the Asset contains.
			@return The number of attributes the Asset contains.
		*/
		unsigned int getAttributeCount();
	};
}

#endif //_MDE_ATTRIBUTE_CONTAINER_ASSET_H_
