//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.collision;

import java.awt.Dimension;
import java.awt.Point;
import java.awt.Rectangle;
import com.nds.core.gamesengine.GamesEngineException;
/**
 * Collision area that represents a rectangle area for the sprite.
 * @author vikasb
 *
 */
public final class RectangleCollisionArea extends CollisionArea {

	private int nativeRef;
	private native void constructor(int x, int y, int width, int height) throws GamesEngineException;

	/**
	 * Constructs a collision area with dimension (0,0).
	 * @throws GamesEngineException if native call fails.
	 */
	public RectangleCollisionArea()  throws GamesEngineException
	{
		try{
		constructor(0,0,0,0);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}
	/**
	 * Constructs a collision area with the specified bounds.
	 * @param offsetX  x-offset value of collision area with respect to (0,0) of the sprite.
	 * @param offsetY  y-offset value of collision area with respect to (0,0) of the sprite.
	 * @param width  width of the collision area.
	 * @param height  height of the collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public RectangleCollisionArea(int offsetX, int offsetY, int width, int height)  throws GamesEngineException
	{
		try{
		constructor(offsetX,offsetY,width,height);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Constructs a Rectangle collision area.
	 * @param offsetPosition  offset value with respect to (0,0) of the sprite
	 * @param dimention  dimension of the collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public RectangleCollisionArea(Point offsetPosition, Dimension dimention) throws GamesEngineException{
		try{
		constructor(offsetPosition.x, offsetPosition.y, dimention.width, dimention.height);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Constructs a rectangular collision area.
	 * @param bounds bounds of the collision area with respect to (0,0) of sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public RectangleCollisionArea(Rectangle bounds) throws GamesEngineException{
		try{
		constructor(bounds.x, bounds.y, bounds.width, bounds.height);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * returns x-offset.
	 * @return x x-offset.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getOffsetX() throws GamesEngineException;

	/**
	 * Returns y-offset.
	 * @return y y-offset
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getOffsetY() throws GamesEngineException;

	/**
	 * Returns width of the collision area.
	 * @return width of the collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getWidth() throws GamesEngineException;

	/**
	 * Returns the height of the collision area.
	 * @return the height of the collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getHeight() throws GamesEngineException;

	/**
	 * Returns the offset position of the collision area.
	 * @return offset position of the collision area.
	 */
	public Point getOffsetPosition(){
		return new Point(getOffsetX(), getOffsetY());
	}

	/**
	 * returns the dimension of the collision area.
	 * @return dimension of the collision area.
	 */
	public Dimension getSize(){
		return new Dimension(getWidth(), getHeight());
	}

	/**
	 * Returns bounds of the collision area.
	 * @return bounds of the collision area.
	 */
	public Rectangle getBounds(){
		return new Rectangle(getOffsetX(), getOffsetY(), getWidth(), getHeight());
	}

	/**
	 * Sets the x offset of the collision area.
	 * @param offsetX  x-offset.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setOffsetX(int offsetX) throws GamesEngineException;

	/**
	 * Sets the y-offset of the collision area.
	 * @param offsetY  y offset.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setOffsetY(int offsetY) throws GamesEngineException;

	/**
	 * Sets the width of the collision area.
	 * @param width  width of the collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setWidth(int width) throws GamesEngineException;

	/**
	 * Sets height of the collision area.
	 * @param height  height of the collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setHeight(int height) throws GamesEngineException;

	/**
	 * Sets dimension of the collision area.
	 * @param size  size of the collision area.
	 */
	public void setSize(Dimension size){
		setWidth(size.width);
		setHeight(size.height);
	}

	/**
	 * Sets offset for the collision area with respect to (0,0) of the sprite.
	 * @param offsetPosition  offset with respect to (0,0) of the sprite.
	 */
	public void setOffsetPosition(Point offsetPosition){
		setOffsetX(offsetPosition.x);
		setOffsetY(offsetPosition.y);
	}

	/**
	 * Sets bounds for the animation area.
	 * @param bounds  bounds of the collision area.
	 */
	public void setBounds(Rectangle bounds){
		setOffsetX(bounds.x);
		setOffsetY(bounds.y);
		setWidth(bounds.width);
		setHeight(bounds.height);
	}

	public int getType() {
		return TYPE_RECTANGLE;
	}
}

//[FEATURE_GAMESENGINE_END]//

