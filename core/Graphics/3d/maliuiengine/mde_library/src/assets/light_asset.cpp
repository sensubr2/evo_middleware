/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#include <mde/assets/light_asset.h>
#include <mde/assets/node_asset.h>

namespace MDE
{
	LightAsset::LightAsset()
	{
		targetNode = NULL;
	}

	LightAsset::~LightAsset()
	{
		if (targetNode) targetNode->release();
	}

	void LightAsset::setTargetNode(NodeAsset* targetNode)
	{
		if (this->targetNode) this->targetNode->release();
		this->targetNode = targetNode;
		if(targetNode != NULL)
		{
			this->targetNode->addRef();
		}
	}

	NodeAsset* LightAsset::getTargetNode()
	{
		return targetNode;
	}

	void LightAsset::setLightType(LightType l)
	{
		this->lightType = l;
	}

	LightType LightAsset::getLightType()
	{
		return lightType;
	}


	LightAsset* LightAsset::create()
	{
		return new LightAsset();
	}

	Asset::Type LightAsset::getType()
	{
		return TYPE_LIGHT;
	}

	String LightAsset::getClassName()
	{
		return "LightAsset";
	}
}
