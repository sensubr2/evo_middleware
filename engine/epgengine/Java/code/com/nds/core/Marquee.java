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
*  Task/Module Name    :  com.nds.core.Marquee object implementation
*  File Name           :  Marquee.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   CoulS  $$Date:   Jul 19 2002 15:00:02  $
*
******************************************************************************/

package com.nds.core;

import com.nds.core.daVinci.*;

/**
 * Creates simple text scrolling boxes on the visible screen.
 *
 * <p>This class is actually a simple wrapper around the <code>com.nds.core.daVinci.TextMarquee()</code>
 * class, and is present here to allow non-daVinci applications to create simple text-scrollers.</p>
 */

public final
class Marquee
{
	private
	TextMarquee	tm	=	null;

	/**
	 * @param	text		Text string to use for Marquee text. The string is specified in 
	 *						"display" format. Languages such as Hebrew should have their text
	 *						pre-processed via the classes present in <code>com.nds.core.text</code> sub-package.
	 *
	 * @param	x			Visible screen X coordinate, top-left of marquee area.
	 * @param	y			Visible screen Y coordinate, top-left of marquee area.
	 * @param	w			Pixel width of marquee area.
	 * @param	h			Pixel height of marquee area.
	 * @param	fontName	Name of font face to use for text display.
	 * @param	pointSize	Size of font to use.
	 * @param	textColor	Color to use for rendering text.
	 * @param	backColor	Color to use for marquee background.
	 * @param	scrollAmount	Number of pixels to "scroll" the marquee by on each update. This value
	 *						should be positive for left-to-right scrolling, and -ve for right to left.
	 *
	 * @param	scrollDelay	Millisecond delay between updates.
	 */
	public
	Marquee( String text, int x, int y, int w, int h, String fontName, int pointSize, java.awt.Color textColor, java.awt.Color backColor, int scrollAmount, int scrollDelay )
	{
		final Canvas c = new Canvas( "VISIBLE_SCREEN", x, y, w, h );
		c.setTextMode( Canvas.OPAQUE );
		c.setTextColor( textColor );
		c.setTextBackColor( backColor );		
		final Font f = new Font( fontName, pointSize );
		
		tm = new TextMarquee( c, f, text, scrollAmount, scrollDelay );
	}

	/**
	 * Release resources associated with marquee, and halt any background timer. Once
	 * invoked, the marquee will no longer update, and it's objects are subject to 
	 * garbage collection.
	 */
	public
	void dispose()
	{
		if ( tm != null ) tm.dispose();
		tm = null;
	}

}
