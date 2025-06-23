//[FEATURE_ANIMAGIK_V3_START]//
/* ******************************************************************************
 * Copyright © 2008: NDS Limited                                                *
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
 *                                                                             	*
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  AnimationEngine										*
 *  File Name           :  AnimationSource.java      					        *
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class representing animation source              	*
 *                      :  					                                	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:           $$Date:   Sep 20 2008 15:30:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

//TODO
package com.nds.core.daVinci.animation;

import java.awt.Rectangle;
import com.nds.core.daVinci.Canvas;

/**
 * The <CODE>AnimationSource</CODE> class represents the basic source for
 * Animation.
 *
 * <P>
 * Normally the source would be a Canvas instance, but in an advanced
 * configuration, the source could be another animation itself. Hence this class
 * serves as a base for deriving different types of sources.
 * </P>
 *
 * The same canvas could serve as the source for multiple animations, but should
 * be careful while using <CODE>VISIBLE_SCREEN</CODE> canvases. This is because,
 * the animation engine will be operating on the pixels in-place for
 * visible_screen canvases, particularly when translucent operations are done
 * (E.g., Fade In/Out).
 *
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 *
 */
public class AnimationSource extends AbsAnimationSource{
	protected Canvas canvasObj = null;
	protected Rectangle srcArea = null;

	private AnimationSource() {
		// Forcefully avoiding the use of default constructor.
	}

	/**
	 * Constructs an animation source.
	 *
	 * @param srcCanvasObj
	 *            The daVinci Canvas instance to be used as source for
	 *            animation.
	 * @param srcArea
	 *            The pixel area in the Canvas to be considered for animation
	 *            source.
	 */
	public AnimationSource(Canvas srcCanvasObj, Rectangle srcArea) {
		this.canvasObj = srcCanvasObj;
		this.srcArea = srcArea;
	}

	/**
	 * Method to get the source area considered for the animation.
	 *
	 * @return srcArea Area considered for the animation.
	 */
	public Rectangle getSrcArea() {
		return srcArea;
	}

	/**
	 * Method to get the canvas associated with the animation cfg.
	 *
	 * @return Canvas The canvas associated with the animation cfg.
	 */
	public Canvas getCanvas() {
		return canvasObj;
	}
}
//[FEATURE_ANIMAGIK_V3_END]//

