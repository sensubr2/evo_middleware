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
*  Task/Module Name    :  com.nds.core.daVinci.BlitException 
*  File Name           :  BlitException.java
*  Author              :  Sujay Baliga
*  Originated          :  12th April 2006
*  Description         :  This file contains the Exception implementation used for
*                         Blit Operation.      
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

package com.nds.core.daVinci;

/**
 * <p>
 * This exception is raised when {@link com.nds.core.daVinci.Canvas#blit}
 * /{@link com.nds.core.daVinci.Canvas#blitEx} method is called with an invalid
 * operation.
 * </p>
 *
 */

public class BlitException extends RuntimeException
{
	 /**
     * Constructs a BlitException object
     *
     * @param message		message describing the exception.
     */
    public BlitException(String message)
    {
        super(message);
    }
}
