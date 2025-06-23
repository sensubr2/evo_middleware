//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.animation;

import com.nds.core.gamesengine.sprite.Sprite;

/**
 * AnimationListener is used to register animation callback on performing animation for Sprite objects.
 * @author vikasb
 *
 */
public interface AnimationListener {

	/**
	 * Animation state initialized.
	 */
	public static final int ANIMTION_INIT = 0;
	/**
	 * Animation state started.
	 */
	public static final int ANIMATION_STARTED = (1 << 0);
	
	/**
	 * Animation state cycle complete.This is used to get a callback when a single frame has been animated in case of MultiFrame animation for Image Sprite.
	 */
	public static final int ANIMATION_CYCLE_COMPLETE = (1 << 1);
	
	/**
	 * Animation state stopped.
	 */
	public static final int ANIMATION_STOPPED =  1 << 2;
	
	/**
	 * Animation state complete.
	 */
	public static final int ANIMATION_COMPLETE = 1 << 3;
	
	/**
	 * Animation is started but is waiting for the wait delay.
	 */
	public static final int ANIMATION_WAITING = 1 << 5;
	
	/**
	 * Animation is reset.
	 */
	public static final int ANIMATION_RESET = 1 << 6;
	
	/**
	 * Call back method for asynchronous animations. 
	 * This method is called when the animation state changes and the application has registered for the callback. 
	 * @param animations - array on animations whose states have changed.
	 * @param sprite - the reference of {@link Sprite} for which animation state has changed. 
	 */
	public void animationStatusChanged(Animation animations[], Sprite sprite);
	
	/**
	 * Call back method for asynchronous animations. 
	 * This method is called then the animation state changes and the application has registered for the callback.
	 * @param animations - array on animations whose states have changed.
	 * @param tiledLayer - the reference of {@link TiledLayer} for which animation state has changed.
	 */
//	public void animationStatusChanged(Animation animations[], TiledLayer tiledLayer);
}

//[FEATURE_GAMESENGINE_END]//

