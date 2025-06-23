//[FEATURE_ANIMAGIK_V3_START]//
/* ******************************************************************************
 * Copyright © 2009: NDS Limited                                                *
 *                                                                              *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                              *
 *                                                                              *
 * The copyright of this code and related documentation together with any other *
 * associated intellectual property rights are vested in NDS Limited and may not*
 * be used except in accordance with the terms of the licence that you have     *
 * entered into with NDS Limited. Use of this material without an express       *
 * licence from NDS Limited shall be an infringement of copyright and any other *
 * intellectual property rights that may be incorporated with this material.    *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  AnimationEngine                                      *
 *  File Name           :  RectangleAnimationConfiguration.java                     *
 *  Author              :                                                       *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Configuration for Window animation.                  *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:   1.0  $$Author:           $$Date:   Sep 20 2008 15:30:00  $     *
 *                                                                              *
 ****************************************************************************** */

//TODO

package com.nds.core.daVinci.animation;

import java.awt.Color;
import java.awt.Rectangle;

/**
 * The Rectangle effect for a {@link AnimationCfg}.
 *
 * <P>
 * Using rectangle animation, a filled rectangle can be animated and controlled
 * on the display.
 *
 * The specified <code>startDestRect </code> and <code>endDestRect</code>
 * represents the corresponding pixel area in the display to be considered for
 * the animation. The size and position of the rectangle gradually transforms
 * from <code>startDestRect</code> to <code>endDestRect</code> during the
 * animation.
 *
 * The specified <code>startColor</code> and <code>endColor</code> are used to
 * generate the intermediate color of rectangle frames to achieve color
 * transition effect during animation. The Colors provided could have different
 * translucency level (Alpha) for achieving Fade In/Out effect.
 *
 * Since rectangle animation works with start and end configuration, for area
 * and color, the following effects can be achieved - Fade In/Out rectangle,
 * Zoom In/Out rectangle, Move rectangle and the combination of all these.
 * </P>
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 *
 */

public class RectangleEffect extends AbstractEffect {

	/**
	 * The area in the display where the first rectangle of the animation is
	 * shown.
	 */
	private Rectangle startDestRect = null;

	/**
	 * The area in the display where the last rectangle of the animation is
	 * shown.
	 */
	private Rectangle endDestRect = null;

	/**
	 * <code>startColor</code> represents the color of the first frame of
	 * rectangle the animation.
	 */
	private Color startColor = null;

	/**
	 * <code>endColor</code> represents the color of the last frame of the
	 * rectangle animation. The start and end colors are used to generate the
	 * intermediate colors during the animation.
	 */
	private Color endColor = null;

	/**
	 * Default constructor user to create a rectangular animation effect
	 *
	 * @param startDestRect
	 *            - The area in the display where the first rectangle of the
	 *            animation is shown.
	 * @param endDestRect
	 *            - The area in the display where the last rectangle of the
	 *            animation is shown.
	 * @param startColor
	 *            - This represents the color of the first frame of rectangle
	 *            the animation
	 * @param endColor
	 *            - This represents the color of the last frame of the rectangle
	 *            animation
	 */

	public RectangleEffect(Rectangle startDestRect, Rectangle endDestRect,
			Color startColor, Color endColor) {
		this.type = AnimationCfg.RECTANGLE_EFFECT;
		// Default constructor
		this.startDestRect = startDestRect;
		this.endDestRect = endDestRect;
		this.startColor = startColor;
		this.endColor = endColor;
	}

	/**
	 * Method to get the area in the display where the first rectangle of the
	 * animation is shown.
	 */
	public Rectangle getStartDest() {
		return startDestRect;
	}

	/**
	 * Method to get the area in the display where the last rectangle of the
	 * animation is shown.
	 */
	public Rectangle getEndDest() {
		return endDestRect;
	}

	/**
	 * Method to get the color of the first frame.
	 */
	public Color getStartColor() {
		return startColor;
	}

	/**
	 * Method to get the color of the end frame.
	 */
	public Color getEndColor() {
		return endColor;
	}

	public boolean validate() {
		boolean isValid = true;

		if (startDestRect.x < 0 || startDestRect.y < 0
				|| startDestRect.width < 0 || startDestRect.height < 0
				|| endDestRect.x < 0 || endDestRect.y < 0
				|| endDestRect.width < 0 || endDestRect.height < 0) {
			isValid = false;
		}

		return isValid;
	}
}
//[FEATURE_ANIMAGIK_V3_END]//

