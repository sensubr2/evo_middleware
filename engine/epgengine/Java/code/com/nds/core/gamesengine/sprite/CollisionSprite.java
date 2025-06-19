//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.sprite;

import com.nds.core.gamesengine.collision.CollisionArea;
import com.nds.core.gamesengine.collision.RectangleCollisionArea;
import com.nds.core.gamesengine.GamesEngineException;

/**
 * CollisionSprite is not yet supported.
 * @author joelj
 *
 */
public final class CollisionSprite extends Sprite{
	/**
	 * Constructor for collision sprite
	 * @param collisionArea area to be considered as collision area
	 * @throws GamesEngineException if native call fails.
	 */
	private static final RectangleCollisionArea emptyCollisionArea = new RectangleCollisionArea(0,0,0,0);

	public CollisionSprite(CollisionArea collisionArea)  throws GamesEngineException{
		try{
		constructor(collisionArea);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Default constructor. Uses a null collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public CollisionSprite() throws GamesEngineException{
		try{
			constructor(emptyCollisionArea);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Private native constructor
	 * @param collisionArea Area to be considered as collision area
	 * @throws GamesEngineException if native call fails.
	 */
	private native void constructor(CollisionArea collisionArea)  throws GamesEngineException;

	/**
	 * Paint function for handling display of sprite
	 */
	protected void paint() {

	}

	/**
	 * @param wrapX pixels to wrap horizontally by
	 * @param wrapY pixels to wrap vertically by
	 * @param rotAngle angle to rotate by
	 * @param scaleX horizontal scaling as percentage of original
	 * @param scaleY vertical scaling as percentage of original
	 * @throws GamesEngineException if native call fails.
	 */
	public native void transform(int wrapX, int wrapY, int rotAngle, int scaleX, int scaleY) throws GamesEngineException;

	/**
	 * Return type of sprite
	 * @return Sprite.TYPE_COLLISION
	 */
	public int getType() {
		return Sprite.TYPE_COLLISION;
	}

}

//[FEATURE_GAMESENGINE_END]//

