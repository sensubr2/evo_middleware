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
 *  File Name           :  FadeAnimationCfg.java    					*
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Configuration for Multi-Frame animation.             *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:           $$Date:   Sep 20 2008 15:30:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.daVinci.animation;

/**
 * This data class represents the MultiFrame animation configuration. A list of
 * Animation Sources can be set to a MultiFrame animation, where each frame
 * would be rendered on Animation Plane one by one. The time interval between
 * the frames, will be calculated wrt the duration and total number of frames
 * set.
 *
 *
 * <P>
 * The parameters gives the application the flexibility to set the list of src
 * canvas and what position each and every frame has to be displayed with.
 * </P>
 *
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 */

public class MultiFrameEffect extends AbstractEffect {
	/*
	 * This parameters gives application to set the list of src canvas For
	 * MULTIFRAME_ANIMATION, AnimationSource of AnimationCfg class is
	 * considered as overridden(not used)
	 */
	private AnimationSource sourceList[] = null;

	/**
	 * Default constructor to create a MultiFrame effect
	 *
	 * @param sourceList
	 *            To set the list of source canvas for multi frame animation.
	 */

	public MultiFrameEffect(AnimationSource sourceList[]) {
		this.type = AnimationCfg.MULTIFRAME_EFFECT;
		// Default constructor
		this.sourceList = sourceList;
	}

	/**
	 * Method to get the list of source canvas for multi-frame animation.
	 *
	 * @return array of source canvas.
	 */
	public AnimationSource[] getSourceList() {
		return sourceList;
	}

	public boolean validate() {
		boolean isValid = true;

		if (sourceList == null) {
			isValid = false;
		}

		return isValid;
	}

}
//[FEATURE_ANIMAGIK_V3_END]//

