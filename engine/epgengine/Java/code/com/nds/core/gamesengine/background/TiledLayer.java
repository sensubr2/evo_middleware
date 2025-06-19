//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.background;
import java.awt.Point;
import java.awt.Rectangle;

import com.nds.core.CoreFile;
import com.nds.core.daVinci.Canvas;
import com.nds.core.gamesengine.Image;
import com.nds.core.gamesengine.GamesEngineException;

/**
 * This class provides interfaces for creation of tiled layers and performing various operations on it.
 * @author vikasb
 *
 */
public final class TiledLayer
{

	private int	nativeReference;

	/**
	 * Represents Tile of Rectangle Type.
	 */
	public static final int TILE_TYPE_RECTANGLE = 0;

	/*
	public static final int TILE_TYPE_HEXAGON = 1;
	
	public static final int TILE_TYPE_RHOMBUS = 2;
	*/

	/**
	 * Represents Wrap disabled.
	 */
	public static final int WRAP_DISABLED = 0;

	/**
	 * Indicates Wrap to be performed in X direction.
	 */
	public static final int WRAP_X = 1;

	/**
	 * Indicates Wrap to be performed in Y direction.
	 */
	public static final int WRAP_Y = 2;

	/**
	 * Used to set the event handler
	 * @param evHndl The handler that should be used for callback
	 */
//	private native void natSetTLEventHandler(TiledLayerEventHandler evHndl);

	/**
	 * Tiled layer constructor.
	 * @param rows Number of rows in the tiled layer.
	 * @param columns Number of columns in the tiled layer.
	 * @param tileWidth Width of tiles in the tileset.
	 * @param tileHeight Height of tiles in the tileset.
	 * @param tileType The tile type for the tiled layer. Currently only supports TILE_TYPE_RECTANGLE.
	 * @param tileset Source Tileset image.
	 * @param tilemap Tilemap integer array for the tiled layer.
	 * @param cacheEnabled The cache uses a dynamic canvas of the size of the viewport to enable quicker performance.
	 * @throws GamesEngineException if native call fails.
	 */
	private native void constructor(int rows, int columns, int tileWidth, int tileHeight, int tileType, Image tileset, int[] tilemap, boolean cacheEnabled) throws GamesEngineException;

	/**
	 * Tiled layer constructor accepting Core file as input.
	 * @param tileWidth Width of tiles in the tileset.
	 * @param tileHeight Number of columns in the tiled layer.
	 * @param tileType The tile type for the tiled layer. Currently only supports TILE_TYPE_RECTANGLE.
	 * @param tileset Source Tileset as an image.
	 * @param tilemap Tilemap for the tiled layer as a CoreFile. Needs to have the appropriate header information.
	 * @param cacheEnabled The cache uses a dynamic canvas of the size of the viewport to enable quicker performance.
	 * @throws GamesEngineException if native call fails.
	 */
	private native void constructor(int tileWidth, int tileHeight, int tileType,
									Image tileset, com.nds.core.CoreFile tilemap, boolean cacheEnabled) throws GamesEngineException;

	/**
	 * Tiled layer constructor.
	 * @param rows Number of rows in the tiled layer.
	 * @param columns Number of columns in the tiled layer.
	 * @param tileWidth Width of tiles in the tileset.
	 * @param tileHeight Height of tiles in the tileset.
	 * @param tileType The tile type for the tiled layer. Currently only supports TILE_TYPE_RECTANGLE.
	 * @param tileset Source Tileset image.
	 * @param tilemap Tilemap integer array for the tiled layer.
	 * @param cacheEnabled The cache uses a dynamic canvas of the size of the viewport to enable quicker performance.
	 * @throws GamesEngineException if native call fails.
	 */
	public
	TiledLayer(int rows, int columns, int tileWidth, int tileHeight, int tileType, Image tileset, int[] tilemap, boolean cacheEnabled) throws GamesEngineException
	{
	try{
		constructor(rows,columns,tileWidth,tileHeight,tileType,tileset,tilemap,cacheEnabled);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Tiled layer constructor accepting Corefile as input.
	 * @param tileWidth Width of tiles in the tileset.
	 * @param tileHeight Number of columns in the tiled layer.
	 * @param tileType The tile type for the tiled layer. Currently only supports TILE_TYPE_RECTANGLE.
	 * @param tileset Source Tileset as an Image.
	 * @param tilemap Tilemap for the tiled layer as a CoreFile. Needs to have the appropriate header information.
	 * @param cacheEnabled The cache uses a dynamic canvas of the size of the viewport to enable quicker performance.
	 * @throws GamesEngineException if native call fails.
	 */
	public
	TiledLayer(int tileWidth, int tileHeight, int tileType, Image tileset, com.nds.core.CoreFile tilemap, boolean cacheEnabled) throws GamesEngineException
	{
	try{
		constructor(tileWidth,tileHeight,tileType,tileset,tilemap,cacheEnabled);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}


	/**
	 * Change the tile at a particular location.
	 * @param rowNumber row number of the tile to be changed.
	 * @param columnNumber column number of the tile to be changed.
	 * @param tile Tile index to be set at the location.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setTile(int rowNumber, int columnNumber, int tile) throws GamesEngineException;

	/**
	 * Change the offset of the tilemap associated with the layer.
	 * @param dx number of pixels to move horizontally.
	 * @param dy number of pixels to move vertically.
	 * @return OR'ed value of WRAP_X and WRAP_Y values.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int move(int dx, int dy) throws GamesEngineException;

	/**
	 * Set the current horizontal offset for the tiled layer.
	 * @param offsetX pixels to start the tiled layer at
	 * @return WRAP_X if there is a x-wrap.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int setOffsetX(int offsetX) throws GamesEngineException;

	/**
	 * Set the current vertical offset for the tiled layer.
	 * @param offsetY pixels to start the tiled layer at
	 * @return WRAP_Y if there is a y-wrap.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int setOffsetY(int offsetY) throws GamesEngineException;

	/**
	 * Set a particular tile index as an animating tile
	 * @param index The tile index to make as animating
	 * @param tileSequence Sequence of indexes of tiles to set as the animation.
	 * @param repeatCount Number of times to repeat (-1 for unlimited).
	 * @param retainLastTile If set to false, first tile will be retained on animation complete.
	 */
//	public native void setAnimatedTile(int index, int tileSequence[], int repeatCount, boolean retainLastTile);

	/**
	 * Gets current horizontal offset of the tiled layer.
	 * @return the current horizontal offset.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getOffsetX() throws GamesEngineException;

	/**
	 * Gets current vertical offset of the tiled layer.
	 * @return the current vertical offset.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getOffsetY() throws GamesEngineException;

	/**
	 * Returns the current offset of tiled layer.
	 * @return the current offset as a Point.
	 * @throws GamesEngineException if native call fails.
	 */
	public Point getOffset() throws GamesEngineException{
		Point p;
		try{
			p = new Point(getOffsetX(), getOffsetY());
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
		return p;
	}

	/**
	 * Set the blit parameters for the tiled layer.
	 * @param blitParam Parameters for the blit mode.
	 * @param blitMode Mode of blitting to be assigned. Same as for {@link Canvas}.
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
	 * @return array of blit mode. 0th index is the blit parameter, 1st index is the blit mode.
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
	 * Sets the depth of the tiled layer.
	 * @param depth Sets the display order from farthest to closest in view as depth increases. Has to be a positive integer or zero.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setDepth(int depth) throws GamesEngineException;

	/**
	 * Gets the current depth of the tiled layer.
	 * @return the depth of the tiled layer.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getDepth() throws GamesEngineException;

/*	public native void setCollisionData(byte[] collisionData);
	public native void setCollisionData(CoreFile collisionDataFile); */

	/**
	 * Sets the tileset for use in the tiled layer using a Image.
	 * @param tileset Image for the tileset.
	 * @param tileWidth Width of each tile in the tileset.
	 * @param tileHeight Height of each tile in the tileset.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setTileset(Image tileset,int tileWidth, int tileHeight) throws GamesEngineException;

	/**
	 * Adds a tile set to the existing tile set, using a Image.
	 * The indexing will continue (row-wise) from the last tile number in the existing tile set.
	 * @param tileset Image for the additional tile set.
	 * @param tileWidth Width of each tile in the tile set.
	 * @param tileHeight Height of each tile in the tile set.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void addTileset(Image tileset,int tileWidth, int tileHeight) throws GamesEngineException;

	/**
	 * Sets the tile map for the tiled layer.
	 * @param tilemap Integer array for the tile map.
	 * @param rows Number of rows in the tiled layer.
	 * @param columns Number of columns in the tiled layer.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setTilemap(int[] tilemap,int rows, int columns) throws GamesEngineException;

	/**
	 * Sets the tile map for the tiled layer as a CoreFile.
	 * @param tilemap Contains the map data and the number of rows and columns as part of the CoreFile.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setTilemap(CoreFile tilemap) throws GamesEngineException;

	/**
	 * Determines if the visibility of the tiled layer is currently visible.
	 * @return true or false based on whether the tiled layer is set as visible or invisible.
	 * @throws GamesEngineException if native call fails.
	 */
	public native boolean isVisible() throws GamesEngineException;

	/**
	 * Sets visibility flag for the tiled layer.Default is true.
	 * @param visible Boolean variable used to control the tiled layer visibility.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setVisible(boolean visible) throws GamesEngineException;

	/**
	 * Set the viewport area of the tiled layer. If viewport area is bigger than the size of tilemap, then it begins to repeat tiles around the edges as a pattern of the full tilemap.
	 * @param x top-left position of the viewport.
	 * @param y top-left position of the viewport.
	 * @param width width of the viewport.
	 * @param height height of the viewport.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setViewport(int x, int y, int width, int height) throws GamesEngineException;

	/**
	 * Sets the viewport area of the tiled layer using a rectangle.
	 * @param viewport Rectangle that describes the viewport.
	 * @throws GamesEngineException if native call fails.
	 */
	public void setViewport(Rectangle viewport) throws GamesEngineException{
	try{
		setViewport(viewport.x, viewport.y, viewport.width, viewport.height);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Used to get the viewport of the tiled layer.
	 * @return Rectangle with the dimensions of the viewport within it.
	 * @throws GamesEngineException if native call fails.
	 */
	public native Rectangle getViewport() throws GamesEngineException;

	/**
	 * Set the type of wrapping for the tiled layer to receive a callback on.
	 * @param wrap wrapping configuration.{@link WRAP_X} or {@link WRAP_Y} or an ORed value of both.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setWrap(int wrap) throws GamesEngineException;

	/**
	 * Get the current wrap configuration.
	 * @return an integer which can be a combination of the two wrap formats.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getWrap() throws GamesEngineException;

	/*public native void scale(int xScale, int yScale);

	public native void rotate(int angle);*/

	/**
	 * Get copy of the canvas of a tile at a given index.
	 * @param index Index of the tile in the tileset.
	 * @return Canvas copy of the said index.
	 * @throws GamesEngineException if native call fails.
	 */
	public native Canvas getTile(int index) throws GamesEngineException;

	/**
	 * Begin the tiled layer animations.
	 */
//	public native void startAnimations();

	/**
	 * Stop the tiled layer animations
	 */
//	public native void stopAnimations();

/*	public native void addAnimation(Animation animation);

	public native void removeAnimation(Animation animation);

	public native void removeAllAnimations();

	public native void setAnimationListener(AnimationListener listener);*/

	/**
	 * Get the ID of the tiled layer.
	 * @return identifier of the tiled layer.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getID() throws GamesEngineException;

	/**
	 * Used to set wrap listener
	 * @param listener listener used for the callback
	 */
/*	public void setWrapListener(TiledLayerWrapListener listener)
	{
		TiledLayerEventHandler TL = new TiledLayerEventHandler();
		TL.setListener(listener);
		natSetTLEventHandler(TL);
	}
*/
	/**
	 * Locks the tiled layer to the viewport. Will not allow the tiledlayer to scroll beyond the end.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void lockToViewPort() throws GamesEngineException;

	/**
	 * Unlocks the tiled layer from the viewport. Will allow it to perform wraps.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void unlockFromViewPort() throws GamesEngineException;

/*	public native void setColumns(int columns);

	public native void setRows(int rows);

	public native int getColumns();

	public native int getRows();*/
}

//[FEATURE_GAMESENGINE_END]//

