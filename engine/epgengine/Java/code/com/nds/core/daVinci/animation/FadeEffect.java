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
 *  Description         :  Configuration for Fade animation.            	    *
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
 *
 * The fade effect for a {@link AnimationCfg}.
 *
 * <P>
 * The animation engine takes the starting and ending transparency values as
 * parameters for starting the fading operation.<BR>
 * For Fade-In animation, <CODE>startAlpha</CODE> could be specified as 0 and
 * <CODE>endAlpha</CODE> could be specified as 255.<BR>
 * The vice-versa applies for Fade-Out animation - <CODE>startAlpha</CODE> could
 * be specified as 255 and <CODE>endAlpha</CODE> could be specified as 0.
 * </P>
 *
 * The parameters gives the application the flexibility to decide on the
 * transparency levels to start and end with.
 *
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 */
public class FadeEffect extends AbstractEffect {
	/**
	 * The starting transparency level to be used for fading animation.
	 * <P>
	 * The value could be between 0 to 255, where 0 is fully transparent and 255
	 * fully opaque.
	 * </P>
	 */
	private int startAlpha = 0;

	/**
	 * The ending transparency level to be used for fading animation.
	 * <P>
	 * The value could be between 0 to 255, where 0 is fully transparent and 255
	 * fully opaque.
	 * </P>
	 */
	private int endAlpha = 0;

	/**
	 * Default constructor to create a Fade effect
	 *
	 * @param startAlpha
	 *            the starting transparency level to be used for fading
	 *            animation.
	 * @param endAlpha
	 *            the ending transparency level to be used for fading animation.
	 */

	public FadeEffect(int startAlpha, int endAlpha) {
		this.type = AnimationCfg.FADE_EFFECT;
		// Default constructor
		this.startAlpha = startAlpha;
		this.endAlpha = endAlpha;
	}

	/**
	 * Method to get the start alpha of the fade animation.
	 *
	 * @return start alpha.
	 */
	public int getStartAlpha() {
		return startAlpha;
	}

	/**
	 * Method to get the end alpha of the fade animation.
	 *
	 * @return end alpha
	 */
	public int getEndAlpha() {
		return endAlpha;
	}

	public boolean validate() {
		boolean isValid = true;

		if (startAlpha < 0 || startAlpha > 255 || endAlpha < 0
				|| endAlpha > 255) {
			isValid = false;
		}

		return isValid;
	}

}
//[FEATURE_ANIMAGIK_V3_END]//

