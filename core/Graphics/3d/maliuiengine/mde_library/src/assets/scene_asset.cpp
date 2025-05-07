/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/scene_asset.h>
#include <mde/templates/string.h>
#include <mde/platform.h>

namespace MDE
{
	SceneAsset::SceneAsset()
	{

	}

	SceneAsset::~SceneAsset()
	{
		for (unsigned int i = 0; i < assets.values.getSize(); i++)
		{
			for (unsigned int n = 0; n < assets.values[i]->values.getSize(); n++)
			{
				assets.values[i]->values[n]->release();
			}
			delete assets.values[i];
		}

		for (unsigned int i = 0; i < trees.getSize(); i++)
		{
			delete trees[i];
		}
	}

	SceneAsset* SceneAsset::create()
	{
		return new SceneAsset();
	}

	unsigned int SceneAsset::addAsset(Asset* asset)
	{
		MDE_CHECK(asset, "asset was NULL");
		asset->addRef();
		if (!assets.containsKey(asset->getType()))
		{
			assets.add(asset->getType(), new Map<String, Asset*>());
		}
		return assets[asset->getType()]->add(asset->id, asset);		
	}

	Asset* SceneAsset::getAsset(Asset::Type type, String id)
	{
		if (!assets.containsKey(type)) 
			MDE_GENERAL_ERROR(String("no assets of type ")+textOfType(type)+String(" in the scene"));
		if (assets[type]->containsKey(id))
		{
			return (*assets[type])[id];
		}
		else
		{
			MDE_GENERAL_ERROR(String("no assets of type ")+textOfType(type)
				+String(" match the given id:")+id);
		}
	}

	Asset* SceneAsset::getAsset(Asset::Type type, unsigned int index)
	{
		if (!assets.containsKey(type)) MDE_GENERAL_ERROR(String("no assets of type ")
			+textOfType(type)+String(" in the scene"));
		if (index < assets[type]->values.getSize()) return assets[type]->values[index];
		else MDE_GENERAL_ERROR("index out of bounds");
	}

	unsigned int SceneAsset::getAssetCount(Asset::Type type)
	{
		if (!assets.containsKey(type)) return 0;
		return assets[type]->values.getSize();
	}

	unsigned int SceneAsset::addTree(Tree<NodeAsset*>* tree)
	{
		return trees.add(tree);
	}
	
	Tree<NodeAsset*>* SceneAsset::getTree(unsigned int index)
	{
		return trees[index];
	}

	unsigned int SceneAsset::getTreeCount()
	{
		return trees.getSize();
	}

	void SceneAsset::findAssetNodes(Asset* asset, Tree<NodeAsset*>* tree, Array<Tree<NodeAsset*>*>& outNodes)
	{
		if (!tree) return;
		if (tree->data)
		{
			for (unsigned int i = 0; i < tree->data->getLightCount(); i++)
			{
				if (tree->data->getLight(i) == asset) outNodes.add(tree);
			}
			for (unsigned int i = 0; i < tree->data->getCameraCount(); i++)
			{
				if (tree->data->getCamera(i) == asset) outNodes.add(tree);
			}
			for (unsigned int i = 0; i < tree->data->getBatchCount(); i++)
			{
				if (tree->data->getBatch(i).geometry == asset) outNodes.add(tree);
				if (tree->data->getBatch(i).material == asset) outNodes.add(tree);
			}
		}
		findAssetNodes(asset, tree->getNextSibling(), outNodes);
		findAssetNodes(asset, tree->getFirstChild(), outNodes);
	}

	Asset::Type SceneAsset::getType()
	{
		return Asset::TYPE_SCENE;
	}

	String SceneAsset::getClassName()
	{
		return "SceneAsset";
	}
}
