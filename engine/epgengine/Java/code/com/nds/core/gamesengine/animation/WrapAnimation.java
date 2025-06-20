//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.animation;

import com.nds.core.gamesengine.sprite.ImageSprite;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.core.gamesengine.GamesEngineException;
/**
 * Performs wrap animation asynchronously (supported only for {@link ImageSprite}).
 * @author vikasb
 *
 */
public final class WrapAnimation extends Animation {
	private int nativeReference;
	/**
 	 * Perform wrap animation for an image sprite with given parameters.
	 * @param offsetX
	 * @param offsetY
	 * @param steps
	 * @throws GamesEngineException if native call fails.
	 */
	public WrapAnimation(int offsetX, int offsetY, int steps) throws GamesEngineException{
		super(steps);
		try{
		wrapAnimationConstructor(offsetX, offsetY, steps);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}

	}

	private native void wrapAnimationConstructor(int offsetX, int offsetY, int steps)  throws GamesEngineException;

	
	protected  native void update(Sprite sprite);
	

	/**
	 * @return Returns the type if the animation
	 */
	public int getType(){
		return ANIMATION_TYPE_WRAP;
	}

}

//[FEATURE_GAMESENGINE_END]//

