/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_BITMAP2D_H_
#define _MDE_BITMAP2D_H_

#include <mde/assets/asset.h>
#include <mde/platform.h>

namespace MDE
{
	/**
		Represents a 2D-dimensional bitmap image
		@ingroup Assets
	*/
	class Bitmap2DAsset: public Asset
	{
		/**
			Eidth of the bitmap.
			Use getWidth() to read this field.
		*/
		unsigned int width;

		/**
			Height of the bitmap.
			Use getHeight() to read this field.
		*/
		unsigned int height;

		/**
			Pixel format of the bitmap.
			Use getPixelFormat() to read this field.
		*/
		GLenum pixelFormat;

		/**
			Pointer to the pixels of the bitmap.
			Use getPixels() to read this field.
		*/
		void * pixels;

		/**
			Bitmap memory handle
		*/
		void * bmHandle;

	protected:
		/** 
			Constructs a Bitmap2DAsset with an appropriate pixel buffer based on the parameters.
			@param width The width of the bitmap in pixels.
			@param height The height of the bitmap in pixels.
			@param pixelFormat The format to store pixels in.
		*/
		Bitmap2DAsset(unsigned int width, unsigned int height, GLenum pixelFormat);

		/**
			Protected destructor.
			Use release() to release this class.
		*/
		virtual ~Bitmap2DAsset();

	public:

		/** 
			Instantiates a Bitmap2DAsset with an appropriate pixel buffer based on the parameters.
			Supported pixel formats are GL_LUMINANCE, GL_RGB and GL_RGBA.
			@param width The width of the bitmap in pixels.
			@param height The height of the bitmap in pixels.
			@param pixelFormat The format to store pixels in.
		*/
		static Bitmap2DAsset* create(unsigned int width, unsigned int height, GLenum pixelFormat);

		/**
			Returns the width of a Bitmap2DAsset.
			@return The width of the Bitmap2DAsset.
		*/
		unsigned int getWidth();
		
		/**
			Returns the height of a Bitmap2DAsset.
			@return The height of the Bitmap2DAsset.
		*/
		unsigned int getHeight();
		
		/**
			Returns the pixel format of a Bitmap2DAsset.
			@return The pixel format of the Bitmap2DAsset.
		*/
		GLenum getPixelFormat();
		
		/**
			Returns a pointer to the pixelbuffer used by a Bitmap2DAsset.
			@return A pointer to the pixelbuffer used by the Bitmap2DAsset. 
		*/
		void* getPixels();

		/**
			Flips the bitmap on the Y-axis.
			This is usefull as OpenGL uses an "up-down" coordinate system when addressing textures compared
			to the bitmap loaders.
		*/
		void flipY();
		
		/**
			Copies data into the bitmap.
			The width, height and pixel format of the object is assumed to be the widht, height and pixel format
			of the input data. The pixels are assumed to be tightly packed.
			@param newPixels Pointer to the pixels to copy.
		*/
		void setData(void* newPixels);
		
		/**
			Returns the size, in bytes, of a pixel in the given GL pixel format.
			Supported pixel formats are GL_LUMINANCE, GL_RGB and GL_RGBA.
			@param The pixel format to get byte size for.
			@return The bytes size of a pixel.
		*/
		unsigned int getByteSizeOfPixelFormat(GLenum pixelFormat);

		/* Inherited from Asset */
		virtual Type getType();

		/* Inherited from Object */
		virtual String getClassName();
	};
}

#endif //_MDE_BITMAP2D_H_
