/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#include <mde/assets/camera_asset.h>
#include <mde/assets/node_asset.h>

namespace MDE
{
	CameraAsset::CameraAsset()
	{
		targetNode = NULL;
	}

	CameraAsset::~CameraAsset()
	{
		if (targetNode) targetNode->release();
	}

	CameraAsset* CameraAsset::create()
	{
		return new CameraAsset();
	}

	void CameraAsset::setTargetNode(NodeAsset* targetNode)
	{
		if (this->targetNode) this->targetNode->release();
		this->targetNode = targetNode;
		if(targetNode)
			this->targetNode->addRef();
	}

	NodeAsset* CameraAsset::getTargetNode()
	{
		return targetNode;
	}

	Asset::Type CameraAsset::getType()
	{
		return TYPE_CAMERA;
	}

	String CameraAsset::getClassName()
	{
		return "CameraAsset";
	}
}
