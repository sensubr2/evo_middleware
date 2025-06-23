//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.sprite;

import com.nds.core.gamesengine.Image;
import com.nds.core.gamesengine.collision.CollisionArea;
import com.nds.core.gamesengine.GamesEngineException;
/**
 * Create an image sprite
 * @author joelj
 *
 */
public final class ImageSprite extends Sprite {
	/**
	 * Creates an ImageSprite with the specified image.
	 * @param image Image object to be used as source
	 * @throws GamesEngineException if native call fails.
	 */
	public ImageSprite(Image image)  throws GamesEngineException{
		try{
		constructor(image, null);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}


	/**
	 * Creates an ImageSprite for an array of images. Used for multi frame operations.
	 * @param images Array of images to be used as sources
	 * @throws GamesEngineException if native call fails.
	 */
	public ImageSprite(Image[] images)  throws GamesEngineException{
		try{
		constructor(images, null);
		}
		catch(GamesEngineException e)
		{
			 throw new GamesEngineException();
		}
	}


	/**
	 * Private native constructor that accepts arrays of images and collision areas
	 * @param images Array of images
	 * @param collisionArea Array of collision areas
	 * @throws GamesEngineException if native call fails.
	 */
	private native void constructor(Image images[], CollisionArea collisionArea) throws GamesEngineException;

	/**
	 * Private native constructor that accepts single images and collision area
	 * @param image single image
	 * @param collisionArea single collision area
	 * @throws GamesEngineException if native call fails.
	 */
	private native void constructor(Image image, CollisionArea collisionArea)  throws GamesEngineException;

	/**
	 * Change the current image to the next image from the list of associated images in this sprite. If the end of list has been reached, the current image will be set to the first image of the list.
	 * @return true if the list of frames has completed a wrap. false if wrap is not yet completed.
	 * @throws GamesEngineException if native call fails.
	 */
	public native boolean nextFrame() throws GamesEngineException;

	/**
	 * Change the current image to the previous image from the list of associated images in this sprite. If the start of list has been reached, the current image will be set to the last image of the list.
	 * @return true if the list of frames has completed a wrap. false if wrap is not yet completed.
	 * @throws GamesEngineException if native call fails.
	 */
	public native boolean previousFrame() throws GamesEngineException;

	/**
	 * Set the image sprite to use a particular image
	 * @param frame index of wanted image in the assigned images
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setFrame(int frame) throws GamesEngineException;

	/**
	 * Get the current position in the array of associated images.If only one image is used, multiframe animation has no noticiable effect.
	 * @return index of current image.
	 * @throws GamesEngineException if native call fails.
	 */
	public native int getFrame() throws GamesEngineException;

	/**
	 * Paint function for the sprite
	 * @throws GamesEngineException if native call fails.
	 */
	protected native void paint() throws GamesEngineException;

	/**
	 * Reset the sequence of the images in sprite to the sequence in which the images were added to the sprite.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void resetSequence() throws GamesEngineException;

	/**
	 * Sets a sequence for the assigned images to the sprite.
	 * @param sequence Array of integers that is mapped to the array of images. Larger index number is converted to an acceptable number by a wrap around form.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setSequence(int[] sequence) throws GamesEngineException;

	/**
	 * Get the current assigned sequence
	 * @return array of integers
	 * @throws GamesEngineException if native call fails.
	 */
	public native int[] getSequence() throws GamesEngineException;

	/**
	 * Set an array of images to the existing sprite.The API will replace any image(s) added to the sprite.
	 * @param images array of images
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setImages(Image images[]) throws GamesEngineException;

	/**
	 * Set a single image to the sprite.The API will replace any image(s) added to the sprite.
	 * @param image single image object.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setImage(Image image) throws GamesEngineException;

	/**
	 * Set a single image and collision area to the sprite.The API will replace any image(s) added to the sprite.
	 * @param image single image object
	 * @param collisionArea single collisionArea object
	 * @throws GamesEngineException if native call fails.
	 */
	public native void setImage(Image image, CollisionArea collisionArea) throws GamesEngineException;

	/**
	 * Transform (wrap, rotate and scale the sprite in that order)
	 * When using rotate and scale together, need to remember that after the object is rotated, it is scaled and displayed.
	 * Therefore, the output might not be as expected.
	 * @param wrapX horizontal value to wrap by
	 * @param wrapY vertical value to wrap by
	 * @param rotAngle Angle to rotate the sprite by
	 * @param scaleX Horizontal scale value in forms of percentage of original object
	 * @param scaleY Vertical scale value in forms of percentage of original object
	 * @throws GamesEngineException if native call fails.
	 */
	public native void transform(int wrapX, int wrapY, int rotAngle, int scaleX, int scaleY) throws GamesEngineException;

	/**
	 * Get type of sprite
	 * @return Sprite.TYPE_IMAGE
	 */
	public int getType() {
		return Sprite.TYPE_IMAGE;
	}
}

//[FEATURE_GAMESENGINE_END]//

