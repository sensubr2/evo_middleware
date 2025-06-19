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
 *  File Name           :  AnimationException.java  			                *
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

package com.nds.core.epg.graphics.animation;

import com.nds.buildconfig.BuildConfig;

/**
 * AnimationException is raised if application attempts to perform an 
 * operation on an animation object in an invalid state, or passes an
 * illegal argument to an animation request.
 */
public class AnimationException extends Exception {

    /**
	 * Exception ID
	 */
    private int exceptionID;

    /**
	 * AnimationException raised if application attempts an operation
	 * on an animation object in an invalid state.
	 */
    public static final int INVALID_ANIMATION_STATE = 1;
    
    /**
	 * AnimationException raised if application passes an
	 * illegal argument to an animation request.
	 */
    public static final int ILLEGAL_ARGUMENT = 2;  

    /**
	 * Constructs an AnimationException object
	 */
    public AnimationException() {
		super();
	}
    
    /**
	 * Constructs an AnimationException object with exception id
	 */
   	public AnimationException(final int exceptionId) {   		
		this.exceptionID = exceptionId;
	}
    
    /**
	 * Constructs an AnimationException object with exception id and message string
	 */
    public AnimationException(final int exceptionId, final String message) {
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
	 * @param exceptionID
	 *            exception identifier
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
				case INVALID_ANIMATION_STATE:
					errMsg = "Invalid Animation State";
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
