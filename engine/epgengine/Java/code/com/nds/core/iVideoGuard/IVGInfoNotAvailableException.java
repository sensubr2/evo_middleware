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
*  Task/Module Name    :  iVideoGuard access
*  File Name           :  IVGInfoNotAvailableException.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CoulS  $$Date:   Jul 25 2002 10:04:34  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * This exception is raised when information requested via an iVideoGuard method is not
 * present.
 */
 
public 
class IVGInfoNotAvailableException extends RuntimeException
{

	public 
	IVGInfoNotAvailableException()
	{
		super();
	}

	public 
	IVGInfoNotAvailableException( String msg )
	{
		super( msg );
	}

}
//[FEATURE_IVG_END]//