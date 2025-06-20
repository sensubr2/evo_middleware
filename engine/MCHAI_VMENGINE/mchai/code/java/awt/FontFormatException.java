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
*  Task/Module Name    :  java.awt.FontFormatException object implementation
*  File Name           :  FontFormatException.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   Couls  $$Date:   28 Mar 2002 16:05:26  $
*
******************************************************************************/

package java.awt;

/**
 * Thrown by method createFont in the Font class to indicate that the specified font is bad. 
 */

public 
class FontFormatException extends Exception
{

	/**
	 * Report a FontFormatException for the reason specified.  
	 *
	 * @param	reason	a String message indicating why the font is not accepted.
	 */
	public
	FontFormatException( String reason )
	{
	}
}

