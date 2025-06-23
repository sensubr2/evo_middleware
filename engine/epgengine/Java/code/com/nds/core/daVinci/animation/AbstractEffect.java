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
 *  File Name           :  AbstractEffect.java    					*
 *  Author              :  Uvaraja P                                                     *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Base class for all effect configuration.            	    *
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
 * This Interface class represents the level of desired "effect" to be
 * applied in a {@link BasicAnimation}. It is supposed to be given through a
 * {@link AnimationCfg}. <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 */

public abstract class AbstractEffect {

	/**
	 * Used to get the type of the effect.
	 */
	protected int type;

	/**
	 * This method is used to validate the given parameters to the effect is
	 * valid
	 * 
	 * @return true/false. True if the input is valid else returns false.
	 */
	public abstract boolean validate();
}
//[FEATURE_ANIMAGIK_V3_END]//

