//[FEATURE_GAMESENGINE_START]//

package com.nds.core.gamesengine.animation;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.Sprite;
/**]
 * Performs Scale animation asynchronously.Not supported for Text sprite.
 * @author vikasb
 *
 */
public final class ScaleAnimation extends Animation {
	private int nativeReference;

	/**
	 * Perform scale animation with given parameters.
	 * @param scaleX  percentage scale of x.
	 * @param scaleY  percentage scale of y.
	 * @param steps  number of steps in which the animation is performed.
	 * @throws GamesEngineException if native call fails.
	 */
	public ScaleAnimation(int scaleX, int scaleY, int steps) throws GamesEngineException{
		super(steps);
		try{
		scaleAnimationConstructor(scaleX, scaleY, steps);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}
	
	private native void scaleAnimationConstructor(int scaleX, int scaleY, int steps) throws GamesEngineException;

	protected  native void update(Sprite sprite);
	
	/**
	 * @return Returns the type if the animation
	 */
	public int getType(){
		return ANIMATION_TYPE_SCALE;
	}

}

//[FEATURE_GAMESENGINE_END]//

