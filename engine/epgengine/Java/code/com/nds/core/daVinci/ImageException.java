/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iTV Engine
*  Task/Module Name    :  com.nds.core.daVinci.ImageException 
*  File Name           :  ImageException.java
*  Author              :  Amit Sharma
*  Originated          :  9th April 2006
*  Description         :  This file contains the Exception implementation used for
*                         Animated Image.        
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

package com.nds.core.daVinci;

import com.nds.buildconfig.BuildConfig;
/**
 * <p>
 * This exception is raised when image decoding fails or imageOperation() method is called with an invalid
 * operation or image tag.
 * </p>
 *
 */ 

public class ImageException extends RuntimeException
{
	 /**
     * Constructs an ImageException object
     *
     * @param message     message describing the exception.
     */

    public ImageException(String message)
    {
        super(message);
    }

	/**
     * Constructs an ImageException object, with the given identifier.
     *
     * @param exceptionId      Identifier for the exception.
     */

	public ImageException(int exceptionId) 
	{
		super(getMsg(exceptionId));
	}

	/*
     * Gets the relevant exception message string
     * 
     * @param exceptionID
     *            exception identifier
     * 
     * @return String message
     */

    private static String getMsg(int exceptionId) 
	{
		String message = null;
		if (BuildConfig.IS_DEBUG_BUILD) {
	        switch(exceptionId) 
			{
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
				case AnimatedImageConstants.REPEATED_OPERATION:
					message = "Operation Invalid : Operation Repeated";
					break;
				case AnimatedImageConstants.INVALID_OPERATION_SEQUENCE:
					message = "Incorrect Operation Sequence";
						break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
				default:
					message = "Unrecognised exception";
					break;
	        }
		}
        return message;
    }
}
