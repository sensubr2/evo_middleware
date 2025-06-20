//[FEATURE_ANIMAGIK_V3_START]//
/* ******************************************************************************
 * Copyright ? 2008: NDS Limited                                                *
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
 *  File Name           :  AnimationCfgException.java  			                *
 *  Author              :  Arunkumar C                                          *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  AnimationException class for exception            	*
 *                      :  handling.                                        	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:           $$Date:     $ 	                        *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.daVinci.animation;

import com.nds.buildconfig.BuildConfig;

/**
 * AnimationCfgException is raised if application attempts to configure  
 * an animation object by adding the illegal combination of effects
 * or passes an illegal argument to an animation configuration .
 * 
 * <BR><B>Note:</B>	Usage of this Class shall be restricted only for platforms where the support is being agreed upon.
 *  So get in touch with project team for the availability of this feature<BR>
 */
public class AnimationCfgException extends Exception {

    /**
	 * Exception ID
	 */
    private int exceptionID;

    /**
	 * AnimationCfgException raised if application attempts to add the illegal
	 * combination of effects to an animation object as below.
	 * <UL>
	 * <li>AnimationConfiguration.MOVE_EFFECT + AnimationConfiguration.MOVE_EFFECT
	 * <li>AnimationConfiguration.MULTIFRAME_EFFECT + AnimationConfiguration.MOVE_EFFECT
	 * </UL>
	 */
    public static final int INVALID_EFFECT_COMBINATION = 1;

    /**
	 * AnimationCfgException raised if application passes an
	 * illegal argument to an animation request.
	 */
    public static final int ILLEGAL_ARGUMENT = 2;

    /**
	 * Constructs an AnimationCfgException object
	 */
    public AnimationCfgException() {
		super();
	}

    /**
	 * Constructs an AnimationCfgException object with exception id
	 */
   	public AnimationCfgException(final int exceptionId) {
		this.exceptionID = exceptionId;
	}

    /**
	 * Constructs an AnimationException object with exception id and message string
	 */
    public AnimationCfgException(final int exceptionId, final String message) {
        super(message);
		this.exceptionID = exceptionId;
	}

    /**
	 * Gets the Exception Id of the exception that was thrown
	 *
	 * @return int exception id
	 */
    public int getExceptionId() {
		return this.exceptionID;
	}

    /**
	 * Gets the error message of the id specified
	 *
	 *
	 * @return String message
	 */
    public String getMessage() {

		String errMsg = null;

		if (BuildConfig.IS_DEBUG_BUILD){
			if(super.getMessage() != null)
			{
				errMsg = super.getMessage();
			}
			else
			{
				switch (this.exceptionID) {
				case INVALID_EFFECT_COMBINATION:
					errMsg = "Illegal combination of effects";
					break;

				case ILLEGAL_ARGUMENT:
					errMsg = "Illegal Argument";
					break;

				default:
					errMsg = "Incorrect Exception ID";
					break;
				}
			}
		}

		return errMsg;
	}

	public String toString()
	{
		final String errMsg = getMessage();
		if (errMsg != null) {
			return getClass().getName() + ": " + errMsg;
		} else {
			return getClass().getName();
		}
	}
}
//[FEATURE_ANIMAGIK_V3_END]//

