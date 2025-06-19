//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.collision;

import com.nds.core.gamesengine.sprite.Sprite;

/**
 * CollisionListener is used for asynchronus collision detection between preselected visible elements.
 * @author vikasb
 *
 */
public interface CollisionListener {
	/**
	 * This function is invoked when collision is detected between preselected visible elements.
	 * The result is the list of Sprites that have requested for a call back and are part of collision.
	 * @param collisionGroup  The list of sprites that have collided. The sprites must have registered a collision listener.
	 */
	public void onCollision(Sprite[] collisionGroup);

}

//[FEATURE_GAMESENGINE_END]//

