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
 *  File Name           :  WindoAnimationCfg.java                     *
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

package com.nds.core.daVinci.animation;

import java.awt.Rectangle;

/**
 * The Window effect for a {@link AnimationCfg}.
 * <P>
 * Using the window animation, destination window of the animation can be
 * transformed (moved, resized, etc.,). Source window of the animation can also
 * be controlled in window animation. The specified
 * <code>startSourceWindow</code> and <code>endSourceWindow</code> represents
 * the pixel area of the <i>source Canvas</i> to be considered for the
 * animation. The window to be considered for the animation gradually transforms
 * from <code>startSourceWindow</code> to <code>endSourceWindow</code> during
 * the animation. Similarly, the specified <code>startDestWindow </code> and
 * <code>endDestWindow</code> represent the corresponding pixel area in the
 * display to be considered for the animation. The window to be considered for
 * animation gradually transforms from <code>startDestWindow </code> to
 * <code>endDestWindow</code> during the animation.
 *
 * <b> At any point of time during the animation, current frame of Source Window
 * will be fitted (shrinked/stretched) into the current Destination Window.</b>
 *
 * The window animation provides flexibility to the application to produce a
 * variety of animation effects like wipe, pan, shrink, stretch , zoom etc.,
 *
 * </P>
 *
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 */

public class WindowEffect extends AbstractEffect {
	/**
	 * The area from source canvas that will be shown as a first frame of the
	 * animation.
	 */
	private Rectangle startSourceWindow = null;

	/**
	 * The area from source canvas that will be shown as the last frame of the
	 * animation.
	 */
	private Rectangle endSourceWindow = null;

	/**
	 * The area in the animation plane where the first frame, the
	 * <code>startSourceWindow</code>, of the animation is shown.
	 */
	private Rectangle startDestWindow = null;

	/**
	 * The area in the animation plane where the last frame, the
	 * <code>endSourceWindow</code>, of the animation is shown.
	 */
	private Rectangle endDestWindow = null;

	/**
	 * Default constructor to create a Zoom effect
	 *
	 * @param startSourceWindow
	 *            The area from source canvas that will be shown as a first
	 *            frame of the animation.
	 * @param endSourceWindow
	 *            The area from source canvas that will be shown as the last
	 *            frame of the animation.
	 * @param startDestWindow
	 *            The area in the animation plane where the first frame of the
	 *            startSourceWindow of the animation is shown.
	 * @param endDestWindow
	 *            The area in the animation plane where the last frame of the
	 *            endSourceWindow of the animation is shown.
	 */

	public WindowEffect(Rectangle startSourceWindow, Rectangle endSourceWindow,
			Rectangle startDestWindow, Rectangle endDestWindow) {

		this.type = AnimationCfg.WINDOW_EFFECT;
		// Default constructor
		this.startSourceWindow = startSourceWindow;
		this.endSourceWindow = endSourceWindow;
		this.startDestWindow = startDestWindow;
		this.endDestWindow = endDestWindow;
	}

	/**
	 * Method to get the area of the source canvas that will be shown as a first
	 * frame of the animation.
	 *
	 * @return start area of the source canvas
	 */
	public Rectangle getStartSourceWindow() {
		return startSourceWindow;
	}

	/**
	 * Method to get the area of the source canvas that will be shown as a last
	 * frame of the animation.
	 *
	 * @return end area of the source canvas
	 */
	public Rectangle getEndSourceWindow() {
		return endSourceWindow;
	}

	/**
	 * Method to get the area of the destination canvas that will be shown as a
	 * first frame of the animation.
	 *
	 * @return start area of the destination canvas
	 */
	public Rectangle getStartDestWindow() {
		return startDestWindow;
	}

	/**
	 * Method to get the area of the destination canvas that will be shown as a
	 * last frame of the animation.
	 *
	 * @return end area of the destination canvas
	 */
	public Rectangle getEndDestWindow() {
		return endDestWindow;
	}

	public boolean validate() {
		boolean isValid = true;

		if (startDestWindow.x < 0 || startDestWindow.y < 0
				|| startDestWindow.width < 0 || startDestWindow.height < 0
				|| endDestWindow.x < 0 || endDestWindow.y < 0
				|| endDestWindow.width < 0 || endDestWindow.height < 0
				|| startSourceWindow.x < 0 || startSourceWindow.y < 0
				|| startSourceWindow.width < 0 || startSourceWindow.height < 0
				|| endSourceWindow.x < 0 || endSourceWindow.y < 0
				|| endSourceWindow.width < 0 || endSourceWindow.height < 0) {

			isValid = false;
		}

		return isValid;
	}

}
//[FEATURE_ANIMAGIK_V3_END]//

