/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.awt.ImageImplementation object implementation
*  File Name           :  ImageImplementation.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   CoulS  $$Date:   Sep 10 2002 10:16:14  $
*
******************************************************************************/

package com.nds.core.awt;
import java.awt.Image;


/**
 * This class implements the AWT abstract Image package as found in
 * <code>java.awt.Image</code>. Please see AWT documentation for comments.
 *
 * <p>This is a porting interface - user applications should not call directly
 * any methods in this class</p>
 */

public 
class ImageImplementation extends java.awt.Image
{
	private
	GraphicsImplementation		graphics	=	null;

	public 
	ImageImplementation( int width, int height )
	{
		graphics = new GraphicsImplementation( GraphicsImplementation.DEVICE_MEMORY, 0, 0, width, height );
	}

	public 
	ImageImplementation( int x, int y, int width, int height )
	{
		graphics = new GraphicsImplementation( GraphicsImplementation.DEVICE_OSD2, x, y, width, height );
	}

	public 
	ImageImplementation( byte[] data, int offset, int length )
	{
		graphics = new GraphicsImplementation( GraphicsImplementation.DEVICE_MEMORY, data, offset, length );
	}

    public 
	int getWidth(java.awt.image.ImageObserver observer)
	{
		if ( graphics != null )
		{
			return graphics.originalWidth;
		} else {
			return -1;
		}
	}

    public 
	int getHeight(java.awt.image.ImageObserver observer)
	{
		if ( graphics != null )
		{
			return graphics.originalHeight;
		} else {
			return -1;
		}
	}

    public 
	java.awt.Graphics getGraphics()
	{
		return graphics;
	}

    public 
	Object getProperty(String name, java.awt.image.ImageObserver observer)
	{
		return java.awt.Image.undefinedProperty;
	}

	public	/* overloaded from AWT */
	Image getScaledInstance( int width, int height, int hints )
	{
		ImageImplementation rc = null;
		if ( graphics != null )
		{
			int newWidth = width;
			int newHeight = height;

			if ( ( width < 0 ) && ( height < 0 ) )
			{
				/* both are -ve. use same size I guess */
				newWidth = graphics.originalWidth;
				newHeight = graphics.originalHeight;
			} else {

				if ( width < 0 )		
				{
					/* Make width proportional to new height given original aspect ratio */
					newWidth = ( graphics.originalWidth * newHeight ) / graphics.originalHeight;
				} else if ( height < 0 )
				{
					/* Make height proportional to new width given original aspect ratio */
					newHeight = ( graphics.originalHeight * newWidth ) / graphics.originalWidth;
				}
			}

			final ImageImplementation newImage = new ImageImplementation( newWidth, newHeight );
			final GraphicsImplementation gfx = (GraphicsImplementation)(newImage.getGraphics());
			
			gfx.davinciCanvas.blit( graphics.davinciCanvas, 
									0, 0, graphics.originalWidth-1, graphics.originalHeight-1,
									0, 0, newWidth-1, newHeight-1, 
									0, 
									graphics.davinciCanvas.BLITMODE_SRC_NO_TRANSLATE | graphics.davinciCanvas.BLITMODE_SRC_NO_CLIP | graphics.davinciCanvas.BLITMODE_NO_TRANSPARENT );

			rc = newImage;

		}
		return rc;
	}

	public 
	void flush()
	{
	}

}

