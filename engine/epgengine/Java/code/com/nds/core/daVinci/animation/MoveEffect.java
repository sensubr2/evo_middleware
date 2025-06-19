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
 *  File Name           :  MoveAnimationCfg.java    					*
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Configuration for Move animation.            	    *
 *                      :                                                      	*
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

/**
 * The move effect for a {@link AnimationCfg}.
 *
 * <P>
 * The specified pixel coordinate is used to calculate the end point (endX,
 * endY) and the path for moving the source object(pixel area). The source will
 * be moved from the specified start point to the end point with a smooth
 * animation effect based on the specified duration. The direction of the
 * movement will be calculated by the engine based on the start and end points,
 * and it could be support diagonal movement.
 * </P>
 *
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 *
 */
public class MoveEffect extends AbstractEffect {
	/**
	 * The X coordinate of the point to which source should be moved.
	 */
	private int endX = 0;

	/**
	 * The Y coordinate of the point to which source should be moved.
	 */
	private int endY = 0;

	/**
	 * Default constructor to create a Move effect
	 *
	 * @param endX
	 *            End start X to be used for move animation. The X coordinate of
	 *            the point to which source should be moved.
	 * @param endY
	 *            End start Y to be used for move animation. The Y coordinate of
	 *            the point to which source should be moved.
	 */

	public MoveEffect(int endX, int endY) {
		this.type = AnimationCfg.MOVE_EFFECT;
		// Default constructor
		this.endX = endX;
		this.endY = endY;
	}

	/**
	 * Method to get the X coordinate of the point to which source should be
	 * moved.
	 *
	 * @return destination X Coordinate
	 */
	public int getEndX() {
		return endX;
	}

	/**
	 * Method to get the Y coordinate of the point to which source should be
	 * moved.
	 *
	 * @return destination X Coordinate
	 */
	public int getEndY() {
		return endY;
	}

	public boolean validate() {
		boolean isValid = true;

		if (endX < 0 || endY < 0) {
			isValid = false;
		}
		return isValid;
	}
}
//[FEATURE_ANIMAGIK_V3_END]//

