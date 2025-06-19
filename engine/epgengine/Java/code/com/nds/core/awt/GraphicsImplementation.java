/* ***************************************************************************
*  Copyright (c) 2002-2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.awt.GraphicsImplementation object implementation
*  File Name           :  GraphicsImplementation.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   gibsonw  $$Date:   Sep 09 2003 15:16:36  $
*
******************************************************************************/

package com.nds.core.awt;

import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.Image;
import java.awt.image.ImageObserver;
import java.awt.Graphics;
import java.awt.Color;
import java.awt.Shape; 
import java.awt.Rectangle;


/**
 * This class implements the AWT abstract graphics package as found in
 * <code>java.awt.Graphics</code>. Please see AWT documentation for comments.
 *
 * <p>This is a porting interface - user applications should not call directly
 * any methods in this class</p>
 */

public 
class GraphicsImplementation extends Graphics
{
	public static final int DEVICE_OSD1		=	0;
	public static final int DEVICE_OSD2		=	1;
	public static final int DEVICE_MEMORY	=	2;

	public 
	int			originalWidth		=	0;

	public
	int			originalHeight		=	0;

	public
	com.nds.core.daVinci.Canvas		davinciCanvas = null;

	private
	Font							awtFont			=	null;

	private
	GraphicsImplementation()
	{
		davinciCanvas = null;
	}

	private
	void postConstructor()
	{
		originalWidth	=	davinciCanvas.getAbsoluteWidth();
		originalHeight	=	davinciCanvas.getAbsoluteHeight();
		davinciCanvas.setTextMode( davinciCanvas.TRANSPARENT );
		davinciCanvas.unsetXORMode();
		davinciCanvas.setLineWidth( 1 );

        /* Set a default font for this graphics object. Passing null to
           Font.decode() provides us with a default font. According to the
           Java AWT 1.4.1 specification this should give us a font with the
           family name "dialog"; a size of 12 and a PLAIN style. */
        setFont(Font.decode(null));
	}

	public
	GraphicsImplementation( int deviceType, int x, int y, int width, int height )
	{
		switch( deviceType )
		{
		case DEVICE_OSD1:
			davinciCanvas = new com.nds.core.daVinci.Canvas( "VISIBLE_SCREEN", x, y, width, height );
			break;
		case DEVICE_OSD2:
			davinciCanvas = new com.nds.core.daVinci.Canvas( "OFF_SCREEN", x, y, width, height );
			break;
		case DEVICE_MEMORY:
			davinciCanvas = new com.nds.core.daVinci.Canvas( "DYNAMIC_MEMORY", 0,0, width, height );
			break;
		default:
			/* Exception? */
			break;
		}
		postConstructor();
	}

	public
	GraphicsImplementation( int deviceType, byte[] data, int offset, int length )
	{
		switch( deviceType )
		{
		case DEVICE_OSD1:
			/* actually this is illegal ;-( */
			davinciCanvas = new com.nds.core.daVinci.Canvas( "VISIBLE_SCREEN", data, offset, length );
			break;
		case DEVICE_OSD2:
			/* actually this is illegal ;-( */
			davinciCanvas = new com.nds.core.daVinci.Canvas( "OFF_SCREEN", data, offset, length );
			break;
		case DEVICE_MEMORY:
			davinciCanvas = new com.nds.core.daVinci.Canvas( "DYNAMIC_MEMORY", data, offset, length );
			break;
		default:
			/* Exception? */
			break;
		}
		postConstructor();
	}

	public 
	Graphics create()
	{
		final GraphicsImplementation rc = new GraphicsImplementation();
		rc.davinciCanvas = davinciCanvas.clone();
		return rc;
	}

	public 
	void translate( int x, int y )
	{
		davinciCanvas.translateOrigin( x, y );
	}

	public 
	Color getColor()
	{
		return new Color( davinciCanvas.getGraphicColorRGBA(), true );
	}

	public 
	void setColor( Color c )
	{
		davinciCanvas.setGraphicColor( c.getRGB() );
		davinciCanvas.setBrushColor( c.getRGB() );
		davinciCanvas.setTextColor( c.getRGB() );
	}

	public 
	void setPaintMode()
	{
		davinciCanvas.unsetXORMode();
	}

	public 
	void setXORMode( Color c )
	{
		davinciCanvas.setXORMode( c.getRGB() );
	}

	public 
	Font getFont()
	{
		return awtFont;
	}

	public 
	void setFont( Font f )
	{
		awtFont = f;
		davinciCanvas.setFont( NativeFontWrapper.getNativeFontReference( f ) );
	}

	/**
	 * Implemented.
	 */
	public 
	FontMetrics getFontMetrics( Font f )
	{
		return NativeFontWrapper.getFontMetricsFromAWTFont(f);
	}

	public 
	Rectangle getClipBounds()
	{
		return davinciCanvas.getClip();
	}

	public 
	void clipRect( int x, int y, int width, int height )
	{
		davinciCanvas.chainClip( x,y,width,height );
	}

	public 
	void setClip( int x, int y, int width, int height )
	{
		davinciCanvas.setClip( x, y, width, height );
	}

	public 
	Shape getClip()
	{
		return getClipBounds();
	}

	public 
	void setClip( Shape s )
	{
		if ( s == null ) 
		{
			davinciCanvas.clearClip();
		} else {
			final Rectangle r = (Rectangle)s;
			setClip( r.x, r.y, r.width, r.height );
		}
	}

	public 
	void copyArea( int x, int y, int width, int height, int dx, int dy )
	{
		davinciCanvas.copyArea( x,y,width,height,dx,dy );
	}

	public 
	void drawLine( int x1, int y1, int x2, int y2 )
	{
		davinciCanvas.drawLine( x1, y1, x2, y2 );
	}

	public 
	void fillRect( int x, int y, int width, int height )
	{
		davinciCanvas.fillRect( x,y,width,height );
	}

	public 
	void clearRect( int x, int y, int width, int height )
	{
		davinciCanvas.clearRect( x,y,width,height );
	}

    public /* deliberately overloaded from java.awt.Graphics - this is faster */
	void drawRect(int x, int y, int width, int height) 
	{
		davinciCanvas.drawRect( x, y, width+1, height+1 );	/* Note the +1, only works for single pixel lines, AWT is weird */
	}

	public 
	void drawRoundRect( int x, int y, int width, int height, int arcWidth, int arcHeight )
	{
		width++;
		height++;

		drawLine( x+(arcWidth/2), y,               x+width-(arcWidth/2), y                      );
		drawLine( x+(arcWidth/2), y+height-1,      x+width-(arcWidth/2), y + height - 1         );
		drawLine( x,              y+(arcHeight/2), x,                    y+height-(arcHeight/2) );
		drawLine( x+width-1,      y+(arcHeight/2), x+width-1,			 y+height-(arcHeight/2) );

		drawArc( x,					y,					arcWidth, arcHeight, 90, 90 );
		drawArc( x+width-arcWidth,	y,					arcWidth, arcHeight,  0, 90 );
		drawArc( x,					y+height-arcHeight, arcWidth, arcHeight, 180, 90 );
		drawArc( x+width-arcWidth, y+height-arcHeight, arcWidth, arcHeight, 270, 90 );
	}

	public 
	void fillRoundRect( int x, int y, int width, int height, int arcWidth, int arcHeight )
	{
		fillRect( x+(arcWidth/2), y, width-arcWidth, height );
		fillRect( x, y+(arcHeight/2), width, height-arcHeight );
		fillArc( x,					y,					arcWidth, arcHeight, 90, 90 );
		fillArc( x+width-arcWidth,	y,					arcWidth, arcHeight,  0, 90 );
		fillArc( x,					y+height-arcHeight, arcWidth, arcHeight, 180, 90 );
		fillArc( x+width-arcWidth, y+height-arcHeight, arcWidth, arcHeight, 270, 90 );
	}

	public 
	void drawOval( int x, int y, int width, int height )
	{
		drawArc( x, y, width, height, 0, 360 );
	}

	public 
	void fillOval( int x, int y, int width, int height )
	{
		fillArc( x, y, width, height, 0, 360 );
	}

	public 
	void drawArc( int x, int y, int width, int height, int startAngle, int arcAngle )
	{
		davinciCanvas.drawArc( x, y, width, height, startAngle, arcAngle );
	}

	public 
	void fillArc( int x, int y, int width, int height, int startAngle, int arcAngle )
	{
		davinciCanvas.fillArc( x, y, width, height, startAngle, arcAngle );
	}

	public 
	void drawPolyLine( int[] xpoints, int[] ypoints, int npoints )
	{
		davinciCanvas.polyLine( xpoints, ypoints, npoints, false );
	}

	public 
	void drawPolygon( int[] xpoints, int[] ypoints, int npoints )
	{
		davinciCanvas.polyLine( xpoints, ypoints, npoints, true );
	}

	public 
	void fillPolygon( int[] xpoints, int[] ypoints, int npoints )
	{
		davinciCanvas.polygon( xpoints, ypoints, npoints );
	}

	public 
	void drawString( String string, int x, int y )
	{
		davinciCanvas.drawText( string, x, y-getFontMetrics( awtFont ).getAscent() );
	}

	public 
	boolean drawImage( Image img, int x, int y, ImageObserver observer )
	{
		if ( img == null ) 
		{
			if ( observer != null )
			{
				observer.imageUpdate( img, ImageObserver.ERROR | ImageObserver.ABORT, 0,0,0,0 );
			}
			return false;
		}

		final GraphicsImplementation impl = (GraphicsImplementation)(img.getGraphics());

		davinciCanvas.blit(	impl.davinciCanvas, 0, 0, impl.originalWidth -1, impl.originalHeight-1, 
							x, y, x + impl.originalWidth - 1, y + impl.originalHeight - 1,  
							0, 
							davinciCanvas.BLITMODE_SRC_NO_TRANSLATE | davinciCanvas.BLITMODE_SRC_NO_CLIP );
		return true;
	}

	public 
	boolean drawImage( Image img, int x, int y, int width, int height, ImageObserver observer )
	{
		if ( img == null ) 
		{
			if ( observer != null )
			{
				observer.imageUpdate( img, ImageObserver.ERROR | ImageObserver.ABORT, 0,0,0,0 );
			}
			return false;
		}

		final GraphicsImplementation impl = (GraphicsImplementation)(img.getGraphics());

		davinciCanvas.blit(	impl.davinciCanvas, 0, 0, impl.originalWidth-1, impl.originalHeight-1, 
							x, y, x + width - 1, y + height - 1,
							0, 
							davinciCanvas.BLITMODE_SRC_NO_TRANSLATE | davinciCanvas.BLITMODE_SRC_NO_CLIP );
		return true;
	}

	public 
	boolean drawImage( Image img, int x, int y,	Color bgColor, ImageObserver observer )
	{
		if ( img == null ) 
		{
			if ( observer != null )
			{
				observer.imageUpdate( img, ImageObserver.ERROR | ImageObserver.ABORT, 0,0,0,0 );
			}
			return false;
		}

		final GraphicsImplementation impl = (GraphicsImplementation)(img.getGraphics());

		davinciCanvas.blit(	impl.davinciCanvas, 0, 0, impl.originalWidth-1, impl.originalHeight-1, 
							x, y, x + impl.originalWidth - 1, y + impl.originalHeight - 1,  
							bgColor.getRGB(), 
							davinciCanvas.BLITMODE_SRC_NO_TRANSLATE | davinciCanvas.BLITMODE_HAS_BACKGROUND | davinciCanvas.BLITMODE_SRC_NO_CLIP );
		return true;
	}

	public 
	boolean drawImage( Image img, int x, int y,	int width, int height, Color bgColor, ImageObserver observer )
	{
		if ( img == null ) 
		{
			if ( observer != null )
			{
				observer.imageUpdate( img, ImageObserver.ERROR | ImageObserver.ABORT, 0,0,0,0 );
			}
			return false;
		}

		final GraphicsImplementation impl = (GraphicsImplementation)(img.getGraphics());

		davinciCanvas.blit(	impl.davinciCanvas, 0, 0, impl.originalWidth-1, impl.originalHeight-1, 
							x, y, x + width - 1, y + height - 1,  
							bgColor.getRGB(), 
							davinciCanvas.BLITMODE_SRC_NO_TRANSLATE | davinciCanvas.BLITMODE_HAS_BACKGROUND | davinciCanvas.BLITMODE_SRC_NO_CLIP );
		return true;
	}

	public 
	boolean drawImage( Image img, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, ImageObserver observer )
	{
		if ( img == null ) 
		{
			if ( observer != null )
			{
				observer.imageUpdate( img, ImageObserver.ERROR | ImageObserver.ABORT, 0,0,0,0 );
			}
			return false;
		}

		final GraphicsImplementation impl = (GraphicsImplementation)(img.getGraphics());

		davinciCanvas.blit(	impl.davinciCanvas, sx1, sy1, sx2, sy2,
							dx1, dy1, dx2, dy2,
							0,
							davinciCanvas.BLITMODE_SRC_NO_TRANSLATE | davinciCanvas.BLITMODE_SRC_NO_CLIP);
		return true;
	}

	public 
	boolean drawImage( Image img, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, Color bgColor, ImageObserver observer )
	{
		if ( img == null ) 
		{
			if ( observer != null )
			{
				observer.imageUpdate( img, ImageObserver.ERROR | ImageObserver.ABORT, 0,0,0,0 );
			}
			return false;
		}

		final GraphicsImplementation impl = (GraphicsImplementation)(img.getGraphics());

		davinciCanvas.blit(	impl.davinciCanvas, sx1, sy1, sx2, sy2,
							dx1, dy1, dx2, dy2,
							bgColor.getRGB(), 
							davinciCanvas.BLITMODE_SRC_NO_TRANSLATE | davinciCanvas.BLITMODE_HAS_BACKGROUND | davinciCanvas.BLITMODE_SRC_NO_CLIP );
		return true;
	}

	public 
	void dispose()
	{
		davinciCanvas = null;
		awtFont = null;
		System.gc();
	}

}

