//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.sprite;

import java.awt.Dimension;
import java.awt.Point;
import java.awt.Rectangle;

/**
 * Create sprite of type rectangle
 * @author joelj
 *
 */
public final class RectangleSprite extends Polygon{

	/**
	 * Default constructor. Creates rectangle sprite at (0,0) of size 0.
	 */
	public RectangleSprite(){
		this(0,0,0,0,false);
	}

	/**
	 * Create RectangleSprite with the given parameters.
	 * @param x x position at which to create sprite.
	 * @param y y position at which to create sprite.
	 * @param width width of the sprite.
	 * @param height height of the sprite.
	 * @param fill set as true to fill the sprite, else leave as outline.
	 */
	public RectangleSprite(int x, int y, int width, int height,boolean fill){
		super(null, fill);
		final Point[] points = convertToArray(x, y, width, height);
		setPoints(points);
	}

	/**
	 * Get an array of points from a given rectangle.
	 * @param x top-left position of rectangle.
	 * @param y top-left position of rectangle.
	 * @param width width of rectangle.
	 * @param height height of rectangle.
	 * @return Array of points.
	 */
	private Point[] convertToArray(int x, int y, int width, int height) {
		Point points[] = new Point[5];
		for (int i = 0; i < points.length; i++) {
			points[i] = new Point();
		}
		points[0].x = points[4].x = points[3].x = x;
		points[1].x = points[2].x = x + width;

		points[0].y = points[1].y = points[4].y = y;
		points[2].y = points[3].y = y + height;

		return points;
	}

	/**
	 * Create a rectangle sprite given a position and dimension.
	 * @param position Top left point of rectangle.
	 * @param size Dimensions of rectangle.
	 * @param fill set as true to fill the sprite, else leave as outline.
	 */
	public RectangleSprite(Point position, Dimension size, boolean fill){
		this(position.x, position.y, size.width, size.height, fill);
	}

	/**
	 * Create a rectangle sprite given a source rectangle.
	 * @param rect Rectangle to create sprite from.
	 * @param fill set as true to fill the sprite, else leave as outline.
	 */
	public RectangleSprite(Rectangle rect, boolean fill){
		this(rect.x, rect.y, rect.width, rect.height, fill);
	}

	/**
	 * Paint method of the sprite.
	 */
	protected void paint(){
		super.paint();
	}

	/**
	 * Used to get type of sprite.
	 * @return Sprite.TYPE_RECTANGLE
	 */
	public int getType() {
		return Sprite.TYPE_RECTANGLE;
	}

	/**
	 *  Rotate and scale the rectangle sprite (in that order). Wrap currently not implemented.
	 * @param offsetX Value to wrap horizontally.
	 * @param offsetY Value to wrap vertically.
	 * @param angle Angle by which to rotate the rectanglesprite.
	 * @param scaleX Horizontal scaling expressed in terms of percentage with respect to original dimensions.
	 * @param scaleY Vertical scaling expressed in terms of percentage with respect to original dimensions.
	 */
	public void transform(int offsetX, int offsetY, int angle, int scaleX,
			int scaleY) {
		super.transform(offsetX, offsetY, angle, scaleX, scaleY);
	}

	/**
	 * Set bounds for the existing rectangle sprite.
	 * @param bounds Rectangle which represents new dimensions for sprite.
	 */
	public void setBounds(Rectangle bounds){
		setBounds(bounds.x, bounds.y, bounds.width, bounds.height);
	}

	/**
	 * Set bounds for the existing rectangle sprite.
	 * @param x x position to place sprite.
	 * @param y y position to place sprite.
	 * @param width width to be set for the sprite.
	 * @param height height to be set for the sprite.
	 */
	public void setBounds(int x, int y, int width, int height){
		final Point point[] = convertToArray(x, y, width, height);
		setPoints(point);
	}

}

//[FEATURE_GAMESENGINE_END]//

