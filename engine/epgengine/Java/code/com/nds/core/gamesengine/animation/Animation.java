//[FEATURE_GAMESENGINE_START]//

package com.nds.core.gamesengine.animation;

import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.core.gamesengine.GamesEngineException;

/**
 * A parent class for asynchronous animations.
 * 
 * @author vikasb
 * 
 */
public abstract class Animation {
	private int nativeRef;

	/**
	 * Represents Animation.
	 */
	public final static int ANIMATION_TYPE_ANIMATION = 0;

	/**
	 * Represents Motion Animation.
	 */
	public final static int ANIMATION_TYPE_MOTION = 1;

	/**
	 * Represents MultiFrame Animation.
	 */
	public final static int ANIMATION_TYPE_MULTIFRAME = 2;

	/**
	 * Represents Rotation Animation.
	 */
	public final static int ANIMATION_TYPE_ROTATION = 3;

	/**
	 * Represents Scale Animation.
	 */
	public final static int ANIMATION_TYPE_SCALE = 4;

	/**
	 * Represents Wrap Animation.
	 */
	public final static int ANIMATION_TYPE_WRAP = 5;

	/**
	 * Create an object with only step as parameter
	 * 
	 * @param steps
	 *            - Number of steps the animation is to be executed.
	 */
	protected Animation(int steps) {
		/* Default Constructor */
	}

	/**
	 * Construsts an Asynchronous animation object with for number of steps and
	 * start delay
	 * 
	 * @param steps
	 *            - Number of steps the animation is to be executed.
	 * @param startDelay
	 *            - start delay in number of frame updates for the animation.
	 */
	protected Animation(int steps, int startDelay) {
		/* */
	}

	/**
	 * Set type for callback.
	 * 
	 * @param type
	 *            - ORed value of animation callback types.
	 * @see see {@link AnimationListener} for animation type constants.
	 * @throws GamesEngineException
	 *             if native call fails.
	 */
	public native void setCallbackType(int type) throws GamesEngineException;

	/**
	 * get the total number of steps to be used by the animation.
	 * 
	 * @return the number of steps.
	 * @throws GamesEngineException
	 *             if native call fails.
	 */
	public native int getSteps() throws GamesEngineException;

	/**
	 * Set the number of steps the animation is to be executed.
	 * 
	 * @param steps
	 *            - the number of steps.
	 * @throws GamesEngineException
	 *             if native call fails.
	 */
	public native void setSteps(int steps) throws GamesEngineException;

	/**
	 * Returns the current state of the animation.
	 * 
	 * @return Current state of the Animation (one of the constants in
	 *         {@link AnimationListener}).
	 * @throws GamesEngineException
	 *             if native call fails.
	 */
	public native int getState() throws GamesEngineException;

	/**
	 * The abstract method that needs to be overridden to get callback when the
	 * animation is to be updated give the implementation for custom animation
	 * here.
	 * 
	 * @param sprite
	 *            - the reference of the {@link Sprite} for which the animation
	 *            has to be updated.
	 */
	protected abstract void update(Sprite sprite);

	/**
	 * The abstract method that needs to be overridden to get callback when the
	 * animation is to be updated give the implementation for custom animation
	 * here.
	 * 
	 * @param tiledLayer
	 *            - the reference of the {@link TiledLayer}for which the
	 *            animation has to be updated.
	 */
	// protected abstract void update(TiledLayer tiledLayer);

	/**
	 * Returns the unique ID for the animation.
	 * 
	 * @return
	 */
	// public abstract int getID();

	/**
	 * set the start delay in number of frame updates for the animation.
	 * 
	 * @param startDelay
	 * @throws GamesEngineException
	 *             if native call fails.
	 */
	public native void setStartDelay(int startDelay)
			throws GamesEngineException;

	/**
	 * returns the start delay.
	 * 
	 * @return start delay.
	 * @throws GamesEngineException
	 *             if native call fails.
	 */
	public native int getStartDelay() throws GamesEngineException;

	/**
	 * Returns the type of Animation.
	 * 
	 * @return Returns the type of the animation.
	 */
	public int getType() {
		return ANIMATION_TYPE_ANIMATION;
	}
}
//[FEATURE_GAMESENGINE_END]//

