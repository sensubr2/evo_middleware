//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.collision;

/* TODO: Remove the public from this interface */

/**
 * This class provides interfaces for creation of Collision Areas.
 * @author vikasb
 *
 */
public abstract class CollisionArea {

	public static final int TYPE_RECTANGLE = 0;

	public static final int TYPE_CIRCLE = 1;

	public static final int TYPE_POLYGON = 2;

	CollisionArea() {
		/* Default Constructor */
	}
	/**
	 * returns the type of the collision area.
	 * @return the type of the collision area.
	 */
	public abstract int getType();
}

//[FEATURE_GAMESENGINE_END]//

