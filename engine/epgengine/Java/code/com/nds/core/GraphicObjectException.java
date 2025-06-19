/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : Krakatoa 2
*  Task/Module Name : com.nds.core.GraphicObjectException exception
*  File Name        : GraphicObjectException.java
*  Author           : Will Gibson
*  Originated       : Will Gibson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   gibsonw  $$Date:   Aug 27 2004 14:52:10  $
*
******************************************************************************/

package com.nds.core;

/**
 * This exception is raised when the action that is associated with a method
 * belonging to the {@link com.nds.core.GraphicObject#} class fails.
 */
public class GraphicObjectException extends RuntimeException
{
	public GraphicObjectException()
	{
        super();
	}

    public GraphicObjectException(String msg)
    {
        super(msg);
    }
}
