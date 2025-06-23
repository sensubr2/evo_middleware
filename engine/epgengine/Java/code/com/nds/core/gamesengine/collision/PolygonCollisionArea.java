//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.collision;

import java.awt.Point;
import com.nds.core.gamesengine.GamesEngineException;
/**
 * A collision area that represents a polygon area for collision detection.
 * @author vikasb
 *
 */
public final class PolygonCollisionArea extends CollisionArea {
	private int nativeRef;
	private native void constructor() throws GamesEngineException;
	private native void constructor(Point[] points) throws GamesEngineException;

	/**
	 * Constructs as empty polygon collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public PolygonCollisionArea() throws GamesEngineException
	{
		try{
		constructor();
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Constructs a polygon collision area from the points provided w.r.t to the origin of the colliding object.
	 * Polygon should be convex in nature. For concave polygons behaviour is undefined.
	 * @param points - array of points used to construct the polygon collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public PolygonCollisionArea(Point[] points) throws GamesEngineException
	{
		try{
		constructor(points);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	private native void getPolyPoints(Point[] p);
	private native int getNumPoints();

	/**
	 * Returns an array of points that are the vertices of the polygon.
	 * @return array of points.
	 */
	public Point[] getPoints()
	{
		final int num = getNumPoints();
		final Point[] pt = new Point[num];
		getPolyPoints(pt);
		return pt;
	}

	/**
	 * Set vertices for the polygon collision area.
	 * @param points - array of points that to construct the polygon collision area.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setPoints(Point points[]) throws GamesEngineException;

	public int getType() {
		return TYPE_POLYGON;
	}
}

//[FEATURE_GAMESENGINE_END]//

