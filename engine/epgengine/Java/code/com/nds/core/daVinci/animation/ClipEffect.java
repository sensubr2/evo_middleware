//[FEATURE_ANIMAGIK_V3_START]//
/* ******************************************************************************
 * Copyright © 2011: NDS Limited                                                *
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
 *  Project Name 		:  VMEngine
 *  Task/Module Name 	:  AnimationEngine
 *  File Name 			:  ClipAnimationCfg.java
 *  Author 			    :  Vamsi Palla
 *  Originated 			:
 *  Description			:  Configuration for Clip animation.
 ****************************************************************************** */

package com.nds.core.daVinci.animation;

import java.awt.Rectangle;

/**
 * The clip effect for a {@link AnimationCfg}.
 *
 * <p>
 * This effect apply a dynamic viewport on the destination graphics. The
 * clipping region zooms from the start rectangle to the end rectangle. The zoom
 * can be in or out, it's depends of the size of the two given rectangles.
 * </p>
 *
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 */

public class ClipEffect extends AbstractEffect {

	/**
	 * The area in the display where the first clip(transition start) on the
	 * animation will be applied.
	 */
	private Rectangle startClipArea = null;

	/**
	 * This is the end clip area of animation transition.
	 */
	private Rectangle endClipArea = null;

	/**
	 * Default constructor to create a clip animation effect
	 *
	 * @param startClipArea
	 *            The area in the display where the first clip(transition start)
	 *            on the animation will be applied.
	 * @param endClipArea
	 *            This is the end clip area of animation transition.
	 */

	public ClipEffect(Rectangle startClipArea, Rectangle endClipArea) {
		this.type = AnimationCfg.CLIP_EFFECT;
		// Default constructor
		this.startClipArea = startClipArea;
		this.endClipArea = endClipArea;
	}

	/**
	 * Method to get the start area in the display of the animation transition.
	 *
	 * @return start clip area.
	 */
	public Rectangle getStartClipArea() {
		return startClipArea;
	}

	/**
	 * Method to get the end area in the display of the animation transition.
	 *
	 * @return start clip area.
	 */
	public Rectangle getEndClipArea() {
		return endClipArea;
	}

	public boolean validate() {
		boolean isValid = true;

		if (startClipArea.x < 0 || startClipArea.y < 0
				|| startClipArea.width < 0 || startClipArea.height < 0
				|| endClipArea.x < 0 || endClipArea.y < 0
				|| endClipArea.width < 0 || endClipArea.height < 0) {
			isValid = false;
		}

		return isValid;
	}

}
//[FEATURE_ANIMAGIK_V3_END]//

