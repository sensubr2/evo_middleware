/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Davinci
 *  Task/Module Name    :  com.nds.core.daVinci.MarqueeConfigurartion object implementation
 *  File Name           :  MarqueeConfigurartion.java
 *  Author              :  Shailesh Alva
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:      $$Date:   May 10 2011 15:12:56  $
 *
 ******************************************************************************/
package com.nds.core.daVinci;

/**
 * The <CODE>MarqueeConfiguration</CODE> class represents the basic
 * configuration parameters for a Text Marquee.
 * <P>
 * The parameters are provided as public field members without any set/get
 * methods for efficiency.
 * </P>
 */

public class MarqueeConfiguration {

	/**
	 * Text string to use for Marquee text. The string is specified in "display"
	 * format. Languages such as Hebrew should have their text pre-processed via
	 * the classes present in <code>com.nds.core.text</code> sub-package.
	 */
	public String text = null;

	/**
	 * Coordinates where marquee has to be rendered. If destCanvas is null, then this is w.r.t the Visible screen.
	 * When destCanvas is used, this is w.r.t destCanvas.
	 * When destCanvas is used then make sure this area lies inside the destCanvas area.
	 * If no part of marqueeArea intersects with destCanvas area, an IllegalArgumentException is thrown.
	 */
	public java.awt.Rectangle marqueeArea = null;

	/**
	 * font to use for text display.
	 * 
	 */
	public com.nds.core.daVinci.Font font = null;

	/**
	 * Color to use for rendering text.
	 * 
	 */
	public java.awt.Color textColor = null;

	/**
	 * Specifies the start position of text relative to marquee area and should
	 * be within the marquee area bounds.
	 */
	public java.awt.Point startPosition = null;

	/**
	 * Number of pixels to "scroll" the marquee by on each update. This value
	 * should be positive for left-to-right scrolling(use for Right-Left
	 * languages), and -ve for right to left scrooling(use for Left-Right
	 * language)
	 * Note: Right now, RTL languages are supported for only Bitmap Font Engines.
	 */
	public int scrollAmount = 0;

	/**
	 * Time delay between updates in milliseconds.Defines the speed with which
	 * marquee has to scroll.
	 * 
	 */
	public int scrollDelay = 0;

	/**
	 * Marquee waits for the specified time in milliseconds and starts
	 * scrolling.
	 * 
	 */
	public int startDelay = 0;

	/**
	 * Combination of <code>TextMarquee.MARQUEE_xxx</code> flags to configure
	 * the marquee.
	 * 
	 */
	public int flags = 0;

	/**
	* Set by the user, to a canvas on which the Marquee has to be rendered.
	* IllegalArgumentException is thrown if it is a dynamic or off screen canvas.
	*/
 	public Canvas destCanvas = null;


}
