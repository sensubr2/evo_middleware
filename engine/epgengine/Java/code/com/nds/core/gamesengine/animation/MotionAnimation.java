//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.animation;

import java.awt.Point;

import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.core.gamesengine.GamesEngineException;

/**
 * Motion animation can be used to associate motion to a {@link Sprite}.
 * Motion can be defined by 3 ways.<br>
 *  1. dx, dy component of the motion path.<br>
 *  2. angle and speed for the sprite.<br>
 *  3. array of points along which the sprite is moved.
 *  
 * If the way of movement is set, it overrides the previous way.
 * For example, if dx and dy is set first and points are set later. the dx, dy components will be overridden by the points
 * 
 * Along with motion, other components influencing the motion, like gravity, friction, can be set to the motion.
 * @author vikasb
 *
 */
public final class MotionAnimation extends Animation {

/**
 * Constructs a new Motion animation with number of steps as infinite.
 * @throws GamesEngineException if native call fails.
 */
	public MotionAnimation() throws GamesEngineException{
		super(-1);
		try{
		motionAnimationConstructor(-1);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}

	}
	
	/**
	 * Constructs a Motion animation with specified number of steps. If steps == -1, then the number of steps is infinite.
	 * @param steps - number of steps.
	 * @throws GamesEngineException if native call fails.
	 */
	public MotionAnimation(int steps) throws GamesEngineException {
		super(steps);
		try{
		motionAnimationConstructor(steps);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}
	private native void motionAnimationConstructor(int steps) throws GamesEngineException;

	/**
	 * Sets the dx component for the motion.
	 * @param dx - the dx factor.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setDx(int dx) throws GamesEngineException;
	
	/**
	 * Sets the dy component for the motion.
	 * @param dy
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setDy(int dy) throws GamesEngineException;
	
	/**
	 * Sets the angle for the motion.
	 * @param angle
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setAngle(int angle) throws GamesEngineException;
	
	/**
	 * Sets the speed for the motion.
	 * @param speed - speed for the motion.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setSpeed(int speed) throws GamesEngineException;
	
	/**
	 * Get the dx component.
	 * @return - the dx component of the motion.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getDx() throws GamesEngineException;
	
	/**
	 * Get the dy component of the motion. 
	 * @return - the dy component of the motion.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getDy() throws GamesEngineException;
	
	/**
	 * Gets the Speed of the motion.
	 * @return - speed of the motion.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getSpeed() throws GamesEngineException;
	
	/**
	 * Gets the angle of the motion.
	 * @return angle of the motion
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getAngle() throws GamesEngineException;

	/**
	 * Sets the gravity for the Sprite.
	 * @param gravity - gravity for the {@link Sprite}.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setGravity(int gravity) throws GamesEngineException;
	
	/**
	 *  Returns the set gravity. Gravity for a sprite is set in y direction.
	 * @return - the value of gravity.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getGravity() throws GamesEngineException;
	
	/**
	 * Sets friction for the Sprite. Friction for a sprite is set in x direction.
	 * @param friction - friction for the {@link Sprite}
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setFriction(int friction) throws GamesEngineException;
	
	/**
	 *	Returns the set friction value.
	 * @return - the friction value.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getFriction() throws GamesEngineException;
	
	/**
	/**
	 * Sets Acceleration for the Sprite.
	 * @param acceleration - the value of acceleration for the {@link Sprite} .
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setAcceleration(int acceleration)  throws GamesEngineException;

	/**
	 * Returns the set acceleration value.
	 * @return - the acceleration that is set.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getAcceleration() throws GamesEngineException;
	
	/**
	 * Aligns the geometric center of the sprite with the direction of motion.
	 * @param align - true if alignment is required.
	 */
//	public native void alignSpriteWithDirection(boolean align);
	
	/**
	 * Returns the set alignSpriteWithDirection value. 
	 * @return the set alignSpriteWithDirection value.
	 */
//	public native boolean isAlignSpriteWithDirection();
	
	/**
	 * implementation is given in native.
	 */
	protected  native void update(Sprite sprite);
	
	/**
	 * implementation given in native 
	 */
//	protected native void update(TiledLayer tiledLayer);
	
	/**
	 * Set the array of points for the motion path.
	 * @param points - the array of points in which the animation has to be performed.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setPoints(Point[] points) throws GamesEngineException;
	
	/**
	 * @return Returns the type if the animation
	 */
	public int getType(){
		return ANIMATION_TYPE_MOTION;
	}
}

//[FEATURE_GAMESENGINE_END]//

