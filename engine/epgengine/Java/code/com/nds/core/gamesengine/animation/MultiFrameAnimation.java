//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.animation;

import com.nds.core.gamesengine.sprite.ImageSprite;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.core.gamesengine.GamesEngineException;

/**
 * 
 * @author vikasb
 *
 */

/**
 * Only a {@link ImageSprite} has to be associated with MultiFrame animation.
 * The MultiFrame animation will use the images sequence that is set in the
 * {@link ImageSprite}
 */
public final class MultiFrameAnimation extends Animation {
	
	private int nativeReference;
	
	
	/**
	 * Perform multiframe animation infinitely.
	 * @throws GamesEngineException if native call fails.
	 */
	public MultiFrameAnimation() throws GamesEngineException{
		super(-1);
		try
		{
		multiFrameAnimationConstructor(false, -1);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}
	
	/**
	 *
	 * @param retainLastFrame  to retain last frame when the animation is done. If false, first frame is shown.
	 * @param steps  number of steps the animation is performed.
	 * @throws GamesEngineException if native call fails.
	 */
	public MultiFrameAnimation(boolean retainLastFrame, int steps) throws GamesEngineException{
		super(steps);
		try{
		multiFrameAnimationConstructor(retainLastFrame, steps);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	private native void multiFrameAnimationConstructor( boolean retainLastFrame, int steps) throws GamesEngineException;

	protected native void update(Sprite sprite);
	

	/**
	 * @return Returns the type if the animation
	 */
	public int getType(){
		return ANIMATION_TYPE_MULTIFRAME;
	}
}

//[FEATURE_GAMESENGINE_END]//

