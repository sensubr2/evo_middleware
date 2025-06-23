//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.sprite;

import java.awt.Color;
import java.awt.Dimension;
import java.awt.Point;
import java.awt.Rectangle;

import com.nds.core.daVinci.Canvas;
import com.nds.core.gamesengine.animation.Animation;
import com.nds.core.gamesengine.animation.AnimationListener;
import com.nds.core.gamesengine.background.TiledLayer;
import com.nds.core.gamesengine.collision.CircleCollisionArea;
import com.nds.core.gamesengine.collision.RectangleCollisionArea;
import com.nds.core.gamesengine.collision.PolygonCollisionArea;
import com.nds.core.gamesengine.collision.CollisionArea;
import com.nds.core.gamesengine.collision.CollisionResult;
import com.nds.core.gamesengine.GamesEngineException;

/**
 * Provides Interfaces of basic type of Sprite. 
 * @author joelj
 *
 */
public abstract class Sprite {
	private int nativeReference;

	public static final int TYPE_ARC = 0;

	public static final int TYPE_IMAGE = 1;

	public static final int TYPE_LINE = 2;

	public static final int TYPE_POLYGON = 3;


	public static final int TYPE_RECTANGLE = 4;
	public static final int TYPE_TEXT = 5;
	public static final int TYPE_CONTAINER = 6;
	public static final int TYPE_COLLISION = 7;
	static final int TYPE_GEOMETRIC_SHAPE = 8;

	/**
	 * Align the sprite to the top left center of the canvas bounds..
	 */
	public static final int ALIGNMENT_TOP_LEFT = 0;

	/**
	 * Align the sprite to the top center of the canvas bounds..
	 */
	public static final int ALIGNMENT_TOP_CENTRE = 1;

	/**
	 * Align the sprite to the top right of the canvas bounds..
	 */
	public static final int ALIGNMENT_TOP_RIGHT = 2;

	/**
	 * Align the sprite to the centre left of the canvas bounds..
	 */
	public static final int ALIGNMENT_CENTRE_LEFT = 3;

	/**
	 * Align the sprite to the center of the canvas bounds..
	 */
	public static final int ALIGNMENT_CENTRE = 4;

	/**
	 * Align the sprite to the center right of the canvas bounds..
	 */
	public static final int ALIGNMENT_CENTRE_RIGHT = 5;

	/**
	 * Align the sprite to the bottom left of the canvas bounds..
	 */
	public static final int ALIGNMENT_BOTTOM_LEFT = 6;

	/**
	 * Align the sprite to the bottom center of the canvas bounds.
	 */
	public static final int ALIGNMENT_BOTTOM_CENTER = 7;

	/**
	 * Align the sprite to the bottom right of the canvas bounds.
	 */
	public static final int ALIGNMENT_BOTTOM_RIGHT = 8;

	/**
	 * Align the sprite to the bottom center of the canvas bounds.
	 */
	public static final int ALIGNMENT_CUSTOM = 9;

	private static final int COLLISION_AREA_RECTANGLE = 0;
	private static final int COLLISION_AREA_CIRCLE = 1;
	private static final int COLLISION_AREA_POLYGON = 2;

	/**
	 * Internal animation listener.
	 * @author joelj
	 *
	 */
	private class AnimationListenerImp{
		AnimationListener animationListener;

		/**
		 * Callback method which contains the list of animations that have changed and the associated sprite.
		 * @param animations Array of animations that have completed.
		 * @param sprite Sprite that currently needs to act on the callback.
		 */
		public void animationStatusChanged(Animation[] animations, Sprite sprite) {
			animationListener.animationStatusChanged(animations, sprite);
		}

		/**
		 * Callback method which contains the list of animations that have changed and the associated tiled layer.
		 * @param animations Array of animations that have completed.
		 * @param tiledLayer Tiled Layer for which the callback is expected.
		 */
		public void animationStatusChanged(Animation[] animations,
				TiledLayer tiledLayer) {
		}

		/**
		 * Default constructor.
		 */
		public AnimationListenerImp() {
			/* Default Constructor */
		}

		/**
		 * Set the listener for the animation callbacks.
		 * @param animationListener instance to set as listener.
		 */
		void setListener(AnimationListener animationListener){
			this.animationListener = animationListener;
		}

	}

	/**
	 * Default sprite constructor. Creates it at  (0,0) of size 0.
	 * @throws GamesEngineException if native call fails.
	 */
	public Sprite()  throws GamesEngineException{
		try{
		constructor(0, 0, 0, 0);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Sprite constructor to create at specified coordinates. Size of sprite will be 0.
	 * @param x X position to create the Sprite.
	 * @param y Y position to create the Sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public Sprite(int x, int y)  throws GamesEngineException{
		try{
		constructor(x, y, 0, 0);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Sprite constructor to create with specified dimension.
	 * @param x X position to create the Sprite.
	 * @param y Y position to create the Sprite.
	 * @param width Width to set to sprite.
	 * @param height Height to set to sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public Sprite(int x, int y, int width, int height)  throws GamesEngineException{
		try{
		constructor(x, y, width, height);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Native sprite constructor
	 * @param x X position to create at
	 * @param y Y position to create at
	 * @param width Width to set to sprite
	 * @param height Height to set to sprite
	 * @throws GamesEngineException if native call fails.
	 */
	private native void constructor(int x, int y, int width, int height) throws GamesEngineException;

	/**
	 * setting the crop will cause the cropped sprite to be drawn at (x,y) of
	 * the sprite (offset is not taken care).
	 * Currently not implemented for arc and text sprite.
	 * @param clipBounds clip rectangle of the sprite
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setClipBounds(Rectangle clipBounds) throws GamesEngineException;

	/**
	 * Get the X position of the sprite.
	 * @return x the x position of the sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getX() throws GamesEngineException;

	/**
	 * Set the X position of the sprite.
	 * @param x position to set sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setX(int x) throws GamesEngineException;

	/**
	 * Get the Y position of the sprite.
	 * @return y  the y position of the sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getY() throws GamesEngineException;

	/**
	 * Set the Y position of the sprite.
	 * @param y position to set sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setY(int y) throws GamesEngineException;

	/**
	 * Get the current width of the sprite.
	 * @return width  width of the sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getWidth() throws GamesEngineException;



	/**
	 * Get the current height of the sprite.
	 * @return height  height of sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getHeight() throws GamesEngineException;



	/**
	 * Get the outline color of the sprite.
	 * @return color  the color of the outline.
	 * @throws GamesEngineException if native call fails.
	 */
	public Color getPenColor() throws GamesEngineException {
		return new Color(getPenColorRGB());
	}

	/**
	 * Native function to get outline color.
	 * @return integer in rgba format.
	 * @throws GamesEngineException if native call fails.
	 */
	private native int getPenColorRGB() throws GamesEngineException;

	/**
	 * Set the outline color to the sprite.
	 * @param penColor Color of the outline.
	 * @throws GamesEngineException if native call fails.
	 */
	public void setPenColor(Color penColor) throws GamesEngineException{
		setPenColorRGB(penColor.getRGB());
	}

	/**
	 * Set the outline color to the sprite.
	 * @param rgb rgba format of the outline color.
	 * @throws GamesEngineException if native call fails.
	 */
	private native void setPenColorRGB(int rgb) throws GamesEngineException;

	/**
	 * Get the current width of the outline.
	 * @return width  the width of outline.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getPenWidth() throws GamesEngineException;

	/**
	 * Set the width of the outline.
	 * @param penWidth width of the outline.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setPenWidth(int penWidth) throws GamesEngineException;

	/**
	 * Set the height of the outline
	 * @param penHeight height of the outline
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setPenHeight(int penHeight) throws GamesEngineException;

	/**
	 * Checks for visibility of sprite.
	 * @return true if sprite visible, false otherwise.
	 * @throws GamesEngineException if native call fails.
	 */
	public native boolean isVisible() throws GamesEngineException;

	/**
	 * Set the visibility of the sprite.
	 * @param visible true if the Sprite is to be visible, false if it is to be hidden.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setVisible(boolean visible) throws GamesEngineException;

	/**
	 * Get the fill color of the sprite.
	 * @return Color  fill color of sprite.
	 */
	public Color getFillColor() {
		return new Color(getFillColorRGB());
	}

	/**
	 *  Get the fill color.
	 * @return integer in rgba format
	 */
	private native int getFillColorRGB();

	/**
	 * Set the fill color of the sprite.
	 * @param fillColor Color of the fill to be set.
	 * @throws GamesEngineException if native call fails.
	 */
	public void setFillColor(Color fillColor) throws GamesEngineException {
		setFillColorRGB(fillColor.getRGB());
	}

	/**
	 * Native function to set the fill color.
	 * @param rgb integer in rgba format.
	 * @throws GamesEngineException if native call fails.
	 */
	private native void setFillColorRGB(int rgb) throws GamesEngineException;

	/**
	 * Get the current depth of the sprite.
	 * @return depth  the depth of sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getDepth() throws GamesEngineException;

	/**
	 * Set the depth of the sprite. Higher the depth, closer it is to the front.
	 * @param depth   Depth to be assigned to the sprite.  Has to be a positive integer or zero.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setDepth(int depth) throws GamesEngineException;

	/**
	 * Get the current assigned collision area
	 * @return Current CollisionArea
	 */
/*	public native CollisionArea getCollisionArea();*/

	private native int getCollisionAreaType();

	private native void getRectangleCollisionArea(RectangleCollisionArea area);
	private native void getCircleCollisionArea(CircleCollisionArea area);
	private native void getPolygonCollisionArea(PolygonCollisionArea area);

	/**
	 * Get the current assigned collision area.
	 * @return Current CollisionArea or null if no CollisionArea is assigned.
	 */
	public CollisionArea getCollisionArea() {
		int area_type = 0;
		area_type = getCollisionAreaType();
		switch (area_type) {
		case COLLISION_AREA_RECTANGLE:
			final RectangleCollisionArea area1 = new RectangleCollisionArea();
			getRectangleCollisionArea(area1);
			return area1;

		case COLLISION_AREA_CIRCLE:
			final CircleCollisionArea area2 = new CircleCollisionArea();
			getCircleCollisionArea(area2);
			return area2;

		case COLLISION_AREA_POLYGON:
			final PolygonCollisionArea area3 = new PolygonCollisionArea();
			getPolygonCollisionArea(area3);
			return area3;

		default:
			break;

		}

		return null;
	}


	/**
	 * Set a collision area to the sprite.
	 * @param collisionArea CollisionArea to be set to the sprite.
	 */
	public native void setCollisionArea(CollisionArea collisionArea);

	/**
	 * Get the current pen height.
	 * @return height  the assigned pen height.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getPenHeight() throws GamesEngineException;

	/**
	 * Clear any clip bounds that were assigned to the sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void clearClipBounds() throws GamesEngineException;

	/**
	 * Get the current bounds of the sprite
	 * @param rect Created rectangle in which the values will be filled.
	 * @throws GamesEngineException if native call fails.
	 */
	private native void getSpriteBounds(Rectangle rect) throws GamesEngineException;

	/**
	 * Get the current bounds of the sprite.
	 * @return Rectangle that describes the sprite bounds.
	 */
	public Rectangle getBounds() {
		final Rectangle boundRect = new Rectangle();
		getSpriteBounds(boundRect);
		return boundRect;
	}



	/**
	 * Get the current size of the sprite.
	 * @return Dimension of the sprite.
	 */
	public Dimension getSize() {
		return new Dimension(getWidth(), getHeight());
	}

	/**
	 * Get the current fill status of the sprite.
	 * @return true if the sprite is filled.
	 * @throws GamesEngineException if native call fails.
	 */
	public native boolean isFilled() throws GamesEngineException;

	/**
	 * Set the fill status of the sprite.
	 * @param fill true if the sprite is to be filled.
	 */
	public native void setFill(boolean fill);

	/**
	 * Set the blit parameters for the sprite.
	 * @param blitParam Parameters for the blit mode.
	 * @param blitMode Mode of blitting to be assigned. Same as for Canvas.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setBlitMode(int blitParam, int  blitMode) throws GamesEngineException;

	/**
	 * Get the current blit mode.
	 * @param blitParam Array of blitParam in which the blit parameters will be stored.
	 * @throws GamesEngineException if native call fails.
	 */
	private native void getBlitModeN(int[] blitParam) throws GamesEngineException;

	/**
	 * Get the current blit mode and parameters.
	 * @return array of blit mode -0th index is the blit parameter, 1st index is the blit mode.
	 * @throws GamesEngineException if native call fails.
	 */
	public int[] getBlitMode() throws GamesEngineException
	{
		final int[] blitParams = new int[2];
		try{
		getBlitModeN(blitParams);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
		return blitParams;
	}

	/**
	 * Paint function of sprite
	 */
	protected abstract void paint();

	/**
	 * Set the location of the sprite.
	 * @param position  Point which describes the location.
	 */
	public void setPosition(Point position) {
		setX(position.x);
		setY(position.y);
	}

	/**
	 * Set the location of the sprite
	 * @param x  x position at which to place the sprite.
	 * @param y  y position at which to place the sprite.
	 */
	public void setPosition(int x, int y) {
		setX(x);
		setY(y);
	}

	/**
	 * Get the current location of the sprite.
	 * @return Point  Point that describes the current location.
	 */
	public Point getPosition() {
		return new Point(getX(), getY());
	}

	/**
	 * Get the unique ID assigned to the sprite.
	 * @return id  id of the sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getID() throws GamesEngineException;

	/**
	 * Transform the sprite (wrap, rotate and scale. In that order.)
	 * This API is applicable to very few of the sprites (Mainly ImageSprite and PolySprite)
	 * @param offsetX horizontal value to wrap .
	 * @param offsetY vertical value to wrap .
	 * @param angle Angle to rotate the sprite .
	 * @param scaleX Horizontal scale value in forms of percentage of original object.
	 * @param scaleY Vertical scale value in forms of percentage of original object.
	 */
	public abstract void transform(int offsetX, int offsetY, int angle, int scaleX, int scaleY);

	/**
	 * Get the collision result for this sprite.
	 * @return CollisionResult  The CollisionResult object for the sprite.
	 */
	public CollisionResult getCollisionResult()
	{
		return new CollisionResult(this);
	}

	/**
	 * Get the alignment of the sprite.
	 * @return   alignment of sprite (Sprite.ALIGNMENT_*)
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getAlignment() throws GamesEngineException;

	/**
	 * Set the alignment for the sprite.The alignment tells the position of Sprite on the off screen canvas.
	 * @param alignment  alignment of sprite (Sprite.ALIGNMENT_*)
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setAlignment(int alignment) throws GamesEngineException;

	/**
	 * Get the type of the sprite
	 * @return (Sprite.TYPE_*)
	 */
	public abstract int getType();

	/**
	 * Mark the sprite as dirty.Marking dirty can be done if the sprite needs to be repainted.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void markDirty() throws GamesEngineException;

	/**
	 * Create a Canvas and draw the sprite onto it.
	 * @param drawCanvas Canvas to draw on. Already to be created of right dimension.
	 * @throws GamesEngineException if native call fails.
	 */
	private native void draw2CanvasN(Canvas drawCanvas) throws GamesEngineException;

	/**
	 * Get a canvas with the sprite painted. The canvas obtained can be used to perform additonal operations on the sprite.
	 * @return Canvas  Canvas with sprite painted on it.
	 * @throws GamesEngineException if native call fails.
	 */
	public Canvas draw2Canvas() throws GamesEngineException
	{
		Canvas retCanvas;
		final Rectangle boundRect = getBounds();

		// This is to create canvas.
		retCanvas = new Canvas("DYNAMIC_MEMORY", 0, 0, boundRect.width, boundRect.height);

		// Need to translate origin first time because the sprite draws onto the destination rectangle that is at a global origin. This needs to be translated to local origin.
		retCanvas.translateOrigin(-boundRect.x, -boundRect.y);
		try{
		draw2CanvasN(retCanvas);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}

		// Need to translate origin back so that the object now has the right local origin.
		retCanvas.translateOrigin(boundRect.x, boundRect.y);

		return retCanvas;
	}

	/**
	 * Get the alignment point in terms of local offset.
	 * @param pt  Point which is the offset for the alignment.
	 * @throws GamesEngineException if native call fails.
	 */
	private native void getAlignmentPointN(Point pt) throws GamesEngineException;

	/**
	 * Gets the alignment point for the current sprite, based on ALIGNMENT.
	 * @return Point for the current anchor.
	 * @throws GamesEngineException if native call fails.
	 */
	public Point getAlignmentPoint() throws GamesEngineException
	{
		final Point retPoint = new Point();
		try{
		getAlignmentPointN(retPoint);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
		return retPoint;
	}

	/**
	 * Set a point for the alignment. Alignment type will be set to ALIGNMENT_CUSTOM when the API is invoked.
	 * @param x  x position to set alignment.
	 * @param y  y position to set alignment.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setAlignmentPoint(int x, int y) throws GamesEngineException;

	/**
	 * Start animations for the sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void startAnimations() throws GamesEngineException;

	/**
	 * Start the specified animation for this sprite.
	 * @param animation  the animation that has to be started.
	 */
//	public native void startAnimation(Animation animation);

	/**
	 * Stop animations on the sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void stopAnimations() throws GamesEngineException;

	/**
	 * Add an animation property to the sprite.
	 * @param animation Animation to be assigned by sprite.
	 */
	public void addAnimation(Animation animation){
		natAddAnimation(animation);
	}

	/**
	 * Native implementation for adding animation.
	 * @param animation Animation to be assigned to sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	private native void natAddAnimation(Animation animation) throws GamesEngineException;

	/**
	 * Remove an assigned animation from the sprite.
	 * @param animation Animation to be removed from sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void removeAnimation(Animation animation) throws GamesEngineException;

	/**
	 * Remove all animations assigned to a sprite. Any animations will not affect the sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void removeAllAnimations() throws GamesEngineException;

	/**
	 * Set an animation listener to handle callbacks on any animation completion.
	 * @param listener Listener object for animation callbacks.
	 */
	public  void setAnimationListener(AnimationListener listener){
		final AnimationListenerImp listenerImplementation = new AnimationListenerImp();
		listenerImplementation.setListener(listener);
		natSetAnimationCallbackListener(listenerImplementation);
	}

	/**
	 * Native implementation for setting of animation listener.
	 * @param listener Listener object for animation callbacks.
	 */
	private native void natSetAnimationCallbackListener(AnimationListenerImp listener);

	/**
	 * Starts the specified animation. The animation has to be already added to this sprite before calling start.
	 * No callback will be given when the animation is stared.
	 * @param animation  The animation that needs to be started.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void startAnimation(Animation animation) throws GamesEngineException;

	/**
	 * Stops the specified animation. The animation has to be already added to this sprite before calling start.
	 * No callback will be given when the animation is stopped.
	 * @param animation  The animation that needs to be started.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void stopAnimation(Animation animation) throws GamesEngineException;

	/**
	 * Resets the specified animation. The animation goes to ANIMATION_RESET state after reset is called.
	 * No callback will be given when the animation is reset.
	 * @param animation  The animation that needs to be reset.
	 */
	public native void resetAnimation(Animation animation);

	/**
	 * Resets all animations added to this sprite.
	 */
	public native void resetAllAnimations();

}

//[FEATURE_GAMESENGINE_END]//

