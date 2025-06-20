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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  java.awt.HeadlessException object implementation
*  File Name           :  HeadlessException.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   Couls  $$Date:   28 Mar 2002 16:05:28  $
*
******************************************************************************/

package java.awt;

import java.lang.UnsupportedOperationException;

/**
 * Thrown when code that is dependent on a keyboard, display, or mouse 
 * is called in an environment that does not support a keyboard, display, or mouse. 
 */

public 
class HeadlessException extends UnsupportedOperationException
{

	public 
	HeadlessException()
	{
	}

	public 
	HeadlessException( String msg )
	{
	}

}
