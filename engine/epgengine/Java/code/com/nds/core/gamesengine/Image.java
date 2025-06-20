//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine;

import java.awt.Dimension;

import com.nds.core.CoreFile;
import com.nds.core.daVinci.Canvas;
import com.nds.core.gamesengine.collision.CollisionArea;
/**
 * Image objects that contain the image resource.
 * @author joelj
 *
 */
public class Image {
	private int nativeReference;
	private native void constructor(byte data[], int id) throws GamesEngineException;
	private native void constructor(CoreFile coreFile, int id) throws GamesEngineException;
	private native void constructor(Canvas canvas, int id)  throws GamesEngineException;

	/**
	 * Constructor for image from byte data. Image object created can be referred from the unique id passed.
	 * @param data A byte array consisting of image information.
	 * @param id Number that is used to set a unique ID.
	 * @throws GamesEngineException if native call fails.
	 */
	public Image(byte[] data, int id) throws GamesEngineException{
		try{
		constructor(data, id);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Constructor for image from Corefile data. The corefile object should already have been cached onto STB. Image object created can be referred from the unique id passed.
	 * @param coreFile File that contains image information.
	 * @param id Number that is used to set a unique ID.
	 * @throws GamesEngineException if native call fails.
	 */
	public Image(CoreFile coreFile, int id) throws GamesEngineException{
		try{
		constructor(coreFile, id);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Creates an image from the source canvas. Image object created can be referred from the unique id passed.
	 * @param canvas Source canvas which the image uses as reference.
	 * @param id Number used to set a unique ID.
	 * @throws GamesEngineException if native call fails.
	 */
	public Image(Canvas canvas, int id) throws GamesEngineException{
		try{
		constructor(canvas, id);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}

	/**
	 * Provides unique identification for the Image object. This should have been passed while object creation.
	 * @return the ID assigned to the Image object.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getID() throws GamesEngineException;

	/**
	 * Native implementation of the getBounds function
	 * @param retDim Dimension object in which the result is to be stored.
	 */
	private native void getDimensionN(Dimension retDim);

	/**
	 * Provides the dimension of the image.
	 * @return the created Dimension object which holds the size of this image.
	 */
	public Dimension getDimension()
	{
		final Dimension returnDimension = new Dimension();
		getDimensionN(returnDimension);
		return returnDimension;
	}

	/**
	 * Used to prepare a rotated image.
	 * The size of canvas is determined by finding the bounds when the existing canvas is rotated by the chosen angle.
	 * The canvas is not cropped based on empty pixels at the edges.
	 * @param angle Angle by which the object should be rotated in degrees.
	 * @param id ID to be assigned to the rotated image.
	 * @return a new rotated Image
	 * @throws GamesEngineException if native call fails.
	 */
	public native Image rotate(int angle, int id) throws GamesEngineException;

	/**
	 * Used to prepare a scaled image.
	 * @param scaleX The relative percentage by which the image should be scaled horizontally (100 is the normal size).
	 * @param scaleY The relative percentage by which the image should be scaled vertically (100 is the normal size).
	 * @param id unique ID to be assigned to the scaled image.
	 * @return a new scaled Image.
	 * @throws GamesEngineException if native call fails.
	 */
	public native Image scale(int scaleX, int scaleY, int id) throws GamesEngineException;

	/**
	 * Used to prepare a wrapped image.
	 * @param wrapX The number of pixels to wrap horizontally.
	 * @param wrapY The number of pixels to wrap vertically.
	 * @param id unique ID to be assigned to the wrapped image.
	 * @return a new wrapped Image
	 * @throws GamesEngineException if native call fails.
	 */
	public native Image wrap(int wrapX, int wrapY, int id) throws GamesEngineException;

	/**
	 * Used to get the rectangular bounds of the rotated image.
	 * @param srcRect The rectangle to be rotated.
	 * @param angle The angle by which the rectangle should be rotated.
	 * @return the rotated Rectangle bound.
	 */
//	public native Rectangle getRotatedImageBounds(Rectangle srcRect,int angle);

	/**
	 * Set the area for collision of the image. The area that is set, is considered for collision detection.
	 * @param area Collision area for the image.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setCollisionArea(CollisionArea area) throws GamesEngineException;

}

//[FEATURE_GAMESENGINE_END]//

