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
*  File Name           :  IVGBufferSizeException.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   CoulS  $$Date:   Jul 29 2002 12:04:46  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * This exception is raised when a memory buffer passed to an iVideoGuard method is not
 * large enough for the return data.
 */

public 
class IVGBufferSizeException extends RuntimeException
{

	public 
	IVGBufferSizeException()
	{
		super();
	}

	public 
	IVGBufferSizeException( String msg )
	{
		super( msg );
	}

}
//[FEATURE_IVG_END]//