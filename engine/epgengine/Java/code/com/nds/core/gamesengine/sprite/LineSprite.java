//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.sprite;

import java.awt.Point;

/**
 * LineSprites can be used to draw lines
 */
public final class LineSprite extends Polygon{
	/**
	 * Default constructor. Creates line at (0,0) with size 0.
	 */
	public LineSprite(){
		this(0,0,0,0);
	}
	
	/**
	 * Constructor to create line given the two vertices
	 * @param x1 x position of vertex 1
	 * @param y1 y position of vertex 1
	 * @param x2 x position of vertex 2
	 * @param y2 y position of vertex 2
	 */
	public LineSprite(int x1, int y1, int x2, int y2){
		super(null, false);
		final Point points[] = {new Point(x1, y1), new Point(x2,y2)};
		super.setPoints(points);
	}
	
	/**
	 * Constructor to create line given the two vertices
	 * @param point1 End point 1 of the line
	 * @param point2 End point 2 of the line
	 */
	public LineSprite(Point point1, Point point2){
		this(point1.x, point1.y, point2.x, point2.y);
	}
	
	/**
	 * Set the two end points of an existent line sprite
	 * @param point1 End point 1 of the line
	 * @param point2 End point 2 of the line
	 */
	public void setPoints(Point point1, Point point2){
		final Point points[] = {point1, point2};
		super.setPoints(points);
	}
	
	/**
	 * Get the start point of the line sprite
	 * @param point End point 1 of the line
	 * @return Point
	 */
	public Point getPoint1(){
		return getPoints()[0];
	}
	
	/**
	 * Get the end point of line sprite
	 * @param point End point 2 of the line
	 * @return Point
	 */
	public Point getPoint2(){
		return getPoints()[1];
	}
	
	/**
	 * Return type of sprite
	 * @return Sprite.TYPE_LINE
	 */
	public int getType() {
		return Sprite.TYPE_LINE;
	}

	/**
	 * Rotate and scale the line sprite (in that order). Wrap currently not implemented.
	 * @param offsetX Value to wrap horizontally by
	 * @param offsetY Value to wrap vertically by
	 * @param angle Angle by which to rotate the rectanglesprite by
	 * @param scaleX Horizontal scaling expressed in terms of percentage with respect to original dimensions
	 * @param scaleY Vertical scaling expressed in terms of percentage with respect to original dimensions
	 */
	public void transform(int offsetX, int offsetY, int angle, int scaleX,
			int scaleY) {
		super.transform(offsetX, offsetY, angle, scaleX, scaleY);
	}
	
	
}

//[FEATURE_GAMESENGINE_END]//

