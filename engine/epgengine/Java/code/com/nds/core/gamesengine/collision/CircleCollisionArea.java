//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.collision;

import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.core.gamesengine.GamesEngineException;
/**
 *  A collision area that represents a circular area.
 * @author vikasb
 *
 */

public final class CircleCollisionArea extends CollisionArea {
	private int nativeRef;
	private native void constructor(int OffsetX, int OffsetY, int radius);

	/**
	 * Constructs a circular collision area with radius zero.
	 */
	public CircleCollisionArea()
	{
		constructor(0,0,0);
	}

	/**
	 * Constructs a circle collision area with the specified values of center and the radius.
	 * @param offsetX  x value with respect to (0,0) of the {@link Sprite}
	 * @param offsetY  y value with respect to (0,0) of the {@link Sprite}
	 * @param radius  radius of the collision area.
	 */
	public CircleCollisionArea(int offsetX, int offsetY, int radius)
	{
		constructor(offsetX,offsetY,radius);
	}

	/**
	 * returns the x-offset.
	 * @return  returns x value with respect to (0,0) of the Sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getOffsetX() throws GamesEngineException;

	/**
	 * Returns the y-offset.
	 * @return  returns y value with respect to (0,0) of the Sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getOffsetY() throws GamesEngineException;

	/**
	 * Returns the radius of this collision area.
	 * @return radius the radius of this collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getRadius() throws GamesEngineException;

	/**
	 * sets the x and y offsets for the collision area.
	 * @param offsetX  x-offset for the collision area.
	 * @param offsetY  y-offset for the collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setOffset(int offsetX, int offsetY) throws GamesEngineException;

	/**
	 * Sets the radius of the collision area.
	 * @param radius  the radius of the collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setRadius(int radius) throws GamesEngineException;

	public int getType() {
		return TYPE_CIRCLE;
	}

}

//[FEATURE_GAMESENGINE_END]//

