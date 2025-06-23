//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.sprite;
import com.nds.core.gamesengine.GamesEngineException;
/**
 * Arcsprite can be used to create arcs and circles
 * @author joelj
 *
 */
public final class ArcSprite extends Sprite{
	/**
	 * Default Constructor. Considers radius and position to be 0.
	 * @throws GamesEngineException if native call fails.
	 */
	public ArcSprite() throws GamesEngineException {
		try{
		constructor(0,0,0,0,0,0,false);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Arcsprite constructor. Draws object at (0,0).
	 * @param width horizontal diameter
	 * @param height vertical diameter 
	 * @param startAngle Beginning angle of the arc
	 * @param arcAngle Arc angle (360 for full circle)
	 * @param fill boolean for whether to fill color in arcsprite or leave as outline
	 * @throws GamesEngineException if native call fails.
	 */
	public ArcSprite(int width, int height,int startAngle, int arcAngle, boolean fill) throws GamesEngineException{
		try{
		constructor(0,0,width, height,startAngle, arcAngle, fill);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}
	
	/**
	 * Arc sprite constructor
	 * @param x x position at which to draw arc
	 * @param y y position at which to draw arc
	 * @param width horizontal diameter
	 * @param height vertical diameter 
	 * @param startAngle Beginning angle of the arc
	 * @param arcAngle Arc angle
	 * @param fill boolean for whether to fill color in arcsprite or leave as outline
	 * @throws GamesEngineException if native call fails.
	 */
	public ArcSprite(int x, int y, int width, int height,int startAngle, int arcAngle, boolean fill) throws GamesEngineException{
		try{
		constructor(x, y, width, height,startAngle, arcAngle, fill);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Private native constructor used by all the public constructors
	 * @param x x position at which to draw arc
	 * @param y y position at which to draw arc
	 * @param width horizontal diameter
	 * @param height vertical diameter 
	 * @param startAngle Beginning angle of the arc
	 * @param arcAngle Arc angle
	 * @param fill boolean for whether to fill color in arcsprite or leave as outline
	 * @throws GamesEngineException if native call fails.
	 */
	private native void constructor(int x, int y, int width, int height,int startAngle, int arcAngle, boolean fill) throws GamesEngineException;
	
	protected native void paint();
	
	/**
	 *  Performs rotate first and then scale transformation.
	 *  Transformation will not be as expected as rotation will be improper with different arc width and arc height.
	 * @param wrapX horizontal value to wrap by
	 * @param wrapY vertical value to wrap by
	 * @param rotAngle Angle to rotate the sprite by
	 * @param scaleX Horizontal scale value in forms of percentage of original object
	 * @param scaleY Vertical scale value in forms of percentage of original object
	 * @throws GamesEngineException if native call fails.
	 */
	public native void transform(int wrapX, int wrapY, int rotAngle, int scaleX, int scaleY) throws GamesEngineException;

	/**
	 * Sets starting angle for the arc
	 * @param startAngle angle at which to begin the arc
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setStartAngle(int startAngle) throws GamesEngineException;
	
	/**
	 * Sets arc angle for the arc
	 * @param arcAngle Arc angle
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setArcAngle(int arcAngle) throws GamesEngineException;
	
	/**
	 * Get the start angle of the arc
	 * @return start angle
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getStartAngle() throws GamesEngineException;
	
	/**
	 * Get the arc angle of the arc
	 * @return arc angle
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getArcAngle() throws GamesEngineException;
	
	/**
	 * Return type of sprite
	 * @return Sprite.TYPE_ARC
	 */
	public int getType() {
		return Sprite.TYPE_ARC;
	}
	
}

//[FEATURE_GAMESENGINE_END]//

