/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_SCENE_ASSET_H_
#define _MDE_SCENE_ASSET_H_

#include <mde/templates/array.h>
#include <mde/templates/string.h>
#include <mde/templates/map.h>
#include <mde/templates/tree.h>
#include <mde/assets/asset.h>
#include <mde/assets/node_asset.h>


namespace MDE
{
	/**
		Encapsulates a scene, which consists of nodes and assets.
		@ingroup Assets
	*/
	class SceneAsset : public Asset
	{
	private:
		/**
			Array containing all the node trees in the scene. 
		*/
		Array<Tree<NodeAsset*>*> trees;

		/**
			A map which containes other maps, indexed by asset type. 
			Each sub-map contains the assets, indexed by the assets name.
		*/
		Map<Asset::Type, Map<String, Asset*>* > assets;

		/**
			Private constructor, instantiate this class using create() instead.
		*/
		SceneAsset();

	protected:
		/**
			Protected default destructor.
		*/
		virtual ~SceneAsset();

	public:
		/**
			Creates a new SceneAsset instance.
			@return A pointer to a new SceneAsset instance.
		*/
		static SceneAsset* create();
		
		/**
			Adds an asset to the scene.
			@param asset Pointer to the asset that will be added to the scene.
			@return The index of the inserted asset
		*/
		unsigned int addAsset(Asset* asset);
		
		/**
			Retrieves an asset from the scene, by name.
			@param type The type of the desired asset.
			@param id the string id of the desired asset.
			@return Pointer to the retrieved asset, NULL if no asset was found.
		*/
		Asset* getAsset(Asset::Type type, String id);
		
		/**
			Retrieves an asset from the scene, by index.
			@param type The type of the desired asset.
			@param index of the desired asset, this index is returned when the asset is added to the scene.
			@see addAsset.
			@return Pointer to the retrieved asset, NULL if no asset was found.
		*/
		Asset* getAsset(Asset::Type type, unsigned int index);
		
		/**
			Retrieves the number of assets, of a given type.
			@param type The type of assets that will be counted.
			@return The number of assets, of the given type.
		*/
		unsigned int getAssetCount(Asset::Type type);
		
		/**
			Adds a tree to the scene.
			@param tree Pointer to a tree which consists of NodeAsset pointers.
			@return The index of the inserted tree.
		*/
		unsigned int addTree(Tree<NodeAsset*>* tree);
		
		/**
			Retrieves a tree from the scene.
			@param index The index of the tree that will be retrieved.
			@return A pointer to the tree located at the given index. NULL if no tree is found on this index.
		*/
		Tree<NodeAsset*>* getTree(unsigned int index);
		
		/**
			Gets the number of trees contained in the scene.
			@return The number of trees contained in the scene.
		*/
		unsigned int getTreeCount();

		/**
			Traverses a tree, and constructs a list consisting of all the nodes that reference the given asset.
			@param asset Pointer to the asset to search for
			@param tree Pointer to the tree to search.
			@param outNodes The array all located nodes will be added to.
		*/
		void findAssetNodes(Asset* asset, Tree<NodeAsset*>* tree, Array<Tree<NodeAsset*>*>& outNodes);

		/* Inherited from Asset */ 
		virtual Type getType();
	
		/* Inherited from Object */ 
		virtual String getClassName();

	};
}

#endif //_MDE_SCENE_ASSET_H_
