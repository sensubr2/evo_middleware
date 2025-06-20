//[FEATURE_GAMESENGINE_START]//

package com.nds.core.gamesengine.collision;

import java.awt.Point;

import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.core.gamesengine.GamesEngineException;

/**
 * Collision Manager is a singleton class. Use getInstance() to get the object
 * of the CollisionManager. This class is responsible for associating collision
 * interests between two sprites. Synchronous collision result can be obtained
 * using {@link getCollisionResult()} method. Asynchronous collision callbacks
 * can be registered from this class.
 * 
 * Note: collision is checked between the {@link CollisionArea} associated with
 * the sprites.
 * 
 * @author vikasb
 * 
 */
public class CollisionManager {

	private static CollisionManager collisionManager;
	private CollisionListener collisionListener;

	/**
	 * Internal Collision listener.
	 * 
	 * @author vikasb
	 * 
	 */
	private class CollisionResultListener {
		private void callListener(Sprite[] collisionGroup) {
			if (collisionListener != null) {
				collisionListener.onCollision(collisionGroup);
			}
		}

		protected CollisionResultListener() {
			/* Default Constructor */
		}
	}

	private CollisionManager() {
		create();
	}

	/**
	 * Collision Manager is a singleton class. Returns the instance of
	 * CollisionManager.
	 * 
	 * @return the instance of CollisionManager
	 */
	public static CollisionManager getCollisionManager() {
		if (collisionManager == null) {
			collisionManager = new CollisionManager();
		}
		return collisionManager;
	}

	private native void create() throws GamesEngineException;

	private native void natSetCollisonCB(CollisionResultListener listener);

	/**
	 * Synchronously checks collision between two sprites. The collision is
	 * checked between the {@link CollisionArea} associated for the sprites. If
	 * no collision area is specified then, the Canvas bounds of the sprites
	 * will be considered for collision detection.
	 * 
	 * @param sprite1
	 *            first {@link Sprite}
	 * @param sprite2
	 *            second {@link Sprite}
	 * @return true if the two sprites collide.false otherwise
	 */
	public static native boolean checkCollision(Sprite sprite1, Sprite sprite2);

	/**
	 * Synchronously checks if the point lies inside the {@link CollisionArea}
	 * of the {@link Sprite}. If no collision area is specified then, the Canvas
	 * bounds of the sprite will be considered for collision detection.
	 * 
	 * @param sprite1
	 *            source sprite.
	 * @param point
	 *            point with which the collision needs to be checked.
	 * @return true if the point lies inside the {@link CollisionArea} of the
	 *         sprite.false otherwise.
	 */
	public static native boolean checkCollision(Sprite sprite1, Point point);

	/**
	 * Adds collision interest between two sprites. The result of the collision
	 * can be obtained by the {@link CollisionListener} implementor. If mutual
	 * is true, when the collision happens, the {@link CollisionResult} of
	 * sprite1 will have the reference of sprite2 and {@link CollisionResult} of
	 * sprite2 will reference of sprite1. That is as good as calling
	 * addCollisionInterest(sprite1, sprite2, false);
	 * addCollisionInterest(sprite2, sprite1, false);
	 * 
	 * @param sprite1
	 *            first {@link Sprite}
	 * @param sprite2
	 *            second {@link Sprite}
	 * @param mutual
	 *            if true is passed, then collision interest for sprite1 is
	 *            added to sprite2.
	 */
	public native void addCollisionInterest(Sprite sprite1, Sprite sprite2,
			boolean mutual);

	/**
	 * Removes collision interest of one sprite with another.
	 * 
	 * if mutual == true. then it is same as removeCollisionInterest(sprite1,
	 * sprite2, false); removeCollisionInterest(sprite2, sprite1, false);
	 * 
	 * @param sprite1
	 *            first {@link Sprite}
	 * @param sprite2
	 *            second {@link Sprite}
	 * @param mutual
	 *            removes sprite2's collision interest in sprite1
	 */
	public native void removeCollisionInterest(Sprite sprite1, Sprite sprite2,
			boolean mutual);

	/**
	 * Register the provided listener for asynchronous collision detection. The
	 * listener will be invoked when a collision occurs between the objects
	 * registered using addCollisionInterest().
	 * 
	 * @param listener
	 *            The listener that will be invoked on collision.
	 */
	public void setCollisionListener(CollisionListener listener) {
		collisionListener = listener;
		natSetCollisonCB(new CollisionResultListener());
	}

	/**
	 * Returns an array of sprites that are involved in collision. This the the
	 * way to do synchronous collision checking for all the registered sprites.
	 * 
	 * @return array of Sprites that are involved in collision.
	 */
	public native Sprite[] getCollisionResult();
}

//[FEATURE_GAMESENGINE_END]//

