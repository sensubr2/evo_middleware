//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.sprite;

import java.awt.Point;
import com.nds.core.gamesengine.GamesEngineException;
/**
 * Polygon class used as origination for the RectangleSprite and PolySprite
 * @author joelj
 *
 */
class Polygon extends Sprite {
	/**
	 * Polygon constructor
	 * @param points Array of points to create sprite with
	 * @param fill set as true to fill the sprite
	 * @throws GamesEngineException if native call fails.
	 */
	protected Polygon (Point[] points, boolean fill)  throws GamesEngineException{
		int numOfPoints = 0;
		if(points != null){
			numOfPoints = points.length;
		}
		
		int xCoord[] = new int[numOfPoints];
		int yCoord[] = new int[numOfPoints];
		for (int i = 0; i < numOfPoints; i++) {
			xCoord[i] = points[i].x;
			yCoord[i] = points[i].y;
		}
		try{
		constructor(xCoord, yCoord, fill);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}
	
	/**
	 * Private native constructor for creation of polygon sprites
	 * @param xCoord Array of x co-ordinates of successive vertices
	 * @param yCoord Array of y co-ordinates of successive vertices
	 * @param fill set as true to fill the sprite
	 * @throws GamesEngineException if native call fails.
	 */
	private native void constructor(int[] xCoord,int[] yCoord, boolean fill) throws GamesEngineException;

	/**
	 * Set the points of the polygon
	 * @param points Array of successive points
	 * @throws GamesEngineException if native call fails.
	 */
	protected void setPoints(Point[] points) throws GamesEngineException{
		int xCoord[] = new int[points.length];
		int yCoord[] = new int[points.length];
		for (int i = 0; i < points.length; i++) {
			xCoord[i] = points[i].x;
			yCoord[i] = points[i].y;
		}
		setPoints(xCoord, yCoord);
	}
	
	/**
	 * Private native function to set the points
	 * @param xCoord Array of x co-ordinates of successive vertices
	 * @param yCoord Array of y co-ordinates of successive vertices
	 * @throws GamesEngineException if native call fails.
	 */
	private native void setPoints(int[] xCoord, int[] yCoord) throws GamesEngineException;

	/**
	 * Private native function to get the points of the polygon in the successive order
	 * @param p Created array of points in which to store these points
	 */
	private native void getPolyPoints(Point[] p);

	/**
	 * Native function to get the number of points in polygon
	 * @return number of points
	 */
	protected native int getNumPoints();
	
	/**
	 * Function to get the points from the polygon
	 * @return array of points
	 */
	protected Point[] getPoints()
	{
		final int numPoints = getNumPoints();
		final Point[] p = new Point[numPoints];
		getPolyPoints(p);
		return p;
	}
	
	/**
	 * Paint function for the sprite
	 */
	protected native void paint();

	/**
	 * Transforms the current sprite (wraps, rotates and scales in that order. Wrap not implemented)
	 * @param wrapX Pixels to wrap horizontally by
	 * @param wrapY Pixels to wrap vertically by
	 * @param rotAngle Angle to rotate sprite by
	 * @param scaleX Value to scale sprite horizontally by relative percentage to original dimensions
	 * @param scaleY Value to scale sprite vertically by relative percentage to original dimensions
	 * @throws GamesEngineException if native call fails.
	 */
	public native void transform(int wrapX, int wrapY, int rotAngle, int scaleX, int scaleY) throws GamesEngineException;

	/**
	 * Return type of sprite
	 * @return Sprite.TYPE_POLYGON
	 */
	public int getType() {
		return Sprite.TYPE_POLYGON;
	}

}

//[FEATURE_GAMESENGINE_END]//

