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
*  File Name           :  IVGInvalidParametersException.java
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
 * This exception is raised when a parameter supplied to an iVideoGuard method is incorrect. 
 * (For instance, requesting a property that does not exist).
 */

public 
class IVGInvalidParametersException extends RuntimeException
{

	public 
	IVGInvalidParametersException()
	{
		super();
	}

	public 
	IVGInvalidParametersException( String msg )
	{
		super( msg );
	}

}
//[FEATURE_IVG_END]//