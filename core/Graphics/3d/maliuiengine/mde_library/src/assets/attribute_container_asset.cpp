/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#include <mde/assets/attribute_container_asset.h>

namespace MDE
{
	AttributeContainerAsset::~AttributeContainerAsset()
	{
		for (unsigned int i = 0; i < attributes.getSize(); i++)
		{
			attributes[i]->release();
		}
	}
	
	int AttributeContainerAsset::addAttribute(Attribute* attr)
	{
		MDE_CHECK(attr, "AttributeContainerAsset::addAttribute(): attr was NULL");
		attr->addRef();
		return attributes.add(attr);		
	}
	
	Attribute* AttributeContainerAsset::getAttribute(unsigned int index)
	{
		MDE_CHECK(index < attributes.getSize(), "index out of bounds");
		return attributes[index];
	}

	Attribute* AttributeContainerAsset::getAttribute(String name)
	{
		for (unsigned int i = 0; i < attributes.getSize(); i++)
		{
			if (attributes[i]->name == name) return attributes[i];
		}
		return NULL;
	}

	unsigned int AttributeContainerAsset::getAttributeCount()
	{
		return attributes.getSize();	
	}

}
