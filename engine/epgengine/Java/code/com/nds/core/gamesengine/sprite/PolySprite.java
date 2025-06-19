//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.sprite;
import java.awt.Point;


/**
 * Used to create polygon sprites.
 * If first and last point are same, then its a poly shape (can be filled by setting fill color).
 */
public final class PolySprite extends Polygon{
	/**
	 * Creates a PolySprite with the specified set of points. The fill parameter defines whether the sprite should be filled or not.
	 * @param points Array of consecutive points
	 * @param fill set as true to fill a closed polygon
	 */
	public PolySprite(Point[] points, boolean fill) {
		super(points, fill);
	}

	/**
	 * Set the points for an existing polysprite
	 * @param points Array of consecutive points for polygon
	 */
	public void setPoints(Point[] points) {
		super.setPoints(points);
	}


	/*public Point[] getPoints(){
		int[] xCoord = getXCoodinates();
		int[] yCoord = getYCoordinates();
		Point points[] = new Point[xCoord.length];
		for (int i = 0; i < yCoord.length; i++) {
			points[i] = new Point(xCoord[i],yCoord[i]);
		}
		return points;
	}*/

	/**
	 * Get the number of vertices in the polysprite
	 * @return number of vertices
	 */
	public int getNumPoints(){
		return super.getNumPoints();
	}

	/**
	 * Get the consecutive points of the polysprite
	 * @return array of points
	 */
	public Point[] getPoints()
	{
		return super.getPoints();
	}

	/**
	 * Get type of sprite
	 * @return Sprite.TYPE_POLYGON
	 */
	public int getType() {
		return Sprite.TYPE_POLYGON;
	}

	/**
	 * Rotate and scale the polygon sprite (in that order). Wrap currently not implemented.
	 * @param offsetX Value to wrap horizontally by
	 * @param offsetY Value to wrap vertically by
	 * @param angle Angle by which to rotate the polysprite by
	 * @param scaleX Horizontal scaling expressed in terms of percentage with respect to original dimensions
	 * @param scaleY Vertical scaling expressed in terms of percentage with respect to original dimensions
	 */
	public void transform(int offsetX, int offsetY, int angle, int scaleX,
			int scaleY) {
		super.transform(offsetX, offsetY, angle, scaleX, scaleY);
	}


}

//[FEATURE_GAMESENGINE_END]//

