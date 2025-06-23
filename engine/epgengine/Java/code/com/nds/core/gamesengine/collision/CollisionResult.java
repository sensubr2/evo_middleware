//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.collision;

import com.nds.core.gamesengine.background.TiledLayer;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.core.gamesengine.GamesEngineException;

/**
 * Collision result is a array of sprites passes by collision manager in synchronous or asynchronous collision.
 * Collision Result for all the sprites will be set to null automatically at the end of each update cycle.
 * @author vikasb
 *
 */
public class CollisionResult {
	private Sprite srcSprite;

	private Sprite[] collidedSprites;

	private TiledLayer[] collidedLayers;

	private native Sprite[] getCollisionResult(Sprite sprite) throws GamesEngineException;

	/**
	 * Creates a list of sprites that are involved in collision with the specified sprite.
	 * @param sprite  source sprite for which the collision result has to be obtained.
	 * @throws GamesEngineException if native call fails.
	 */
	public CollisionResult(Sprite sprite) throws GamesEngineException
	{
		collidedSprites = getCollisionResult(sprite);
		// Populate the tiledLayers also
		// Polpulate the indexes also
	}

	/**
	 * Returns a list sprites that are involved in collision.
	 * @return - list of sprites involved in collision.
	 */
	public Sprite[] getSprites()
	{
		return collidedSprites;
	}

	/**
	 * Returns a list of tiled layers involved in collision.
	 * @return list of tiled layers involved in collision.
	 */
//	public TiledLayer[] getTiledLayers()
//	{
		// return the tiledLayers
//		return collidedLayers;
//	}

	/**
	 * Checks whether a {@link Sprite} is in the collision result list.
	 * @param sprite - {@link Sprite} which needs to be checked.
	 * @return - true, If the sprite is present in the collision result list.false, otherwise.
	 */
	public boolean contains(Sprite sprite)
	{
		int i = 0;
		if(collidedSprites != null)
		{
			for(i = 0; i < collidedSprites.length; i++)
			{
				if(sprite == collidedSprites[i])
				{
					return true;
				}
			}
		}
		return false;
	}

	/**
	 * Checks whether a {@link Sprite} with the specified id is in the collision result list.
	 * @param id - id of the {@link Sprite} which needs to be checked.
	 * @return - true, if the sprite with the id in present in the collision result list.false, otherwise.
	 */
	public boolean contains(int id)
	{
		int i = 0;
		if(collidedSprites != null)
		{
			for(i = 0; i < collidedSprites.length; i++)
			{
				if(id == collidedSprites[i].getID())
				{
					return true;
				}
			}
		}
		return false;
	}

	/**
	 * Checks whether a {@link TiledLayer} is in the collision result list.
	 * @param tiledLayer - {@link TiledLayer} which needs to be checked.
	 * @return - true, if the tiled layer in present in the collision result list.
	 */
	public boolean contains(TiledLayer tiledLayer)
	{
		return false;
	}

/*	public int[] getCollidedIndexes(TiledLayer tiledLayer)
	{
	}
	*/
	/**
	 * Calling unlink will remove the specified sprite from current sprite's collision result list.
	 * It will also remove the current sprite from the specified sprite's collision result list.
	 * @param sprite  the sprite that needs to be removed from the collision result list.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void unlink(Sprite sprite) throws GamesEngineException;
}

//[FEATURE_GAMESENGINE_END]//

