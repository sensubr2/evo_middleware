/* ***************************************************************************
*  Copyright (c) 2004  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :            
*  Task/Module Name    :  iVideoGuard access
*  File Name           :  IVGAmbiguousUriException.java
*  Author              :  Chris Hall
*  Originated          :  Chris Hall
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   hallc  $$Date:   Mar 24 2004 12:50:02  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * This exception is raised when an ambiguous URI is given
 */

public 
class IVGAmbiguousUriException extends RuntimeException
{

	public 
	IVGAmbiguousUriException()
	{
		super();
	}

	public 
	IVGAmbiguousUriException( String msg )
	{
		super( msg );
	}

}
//[FEATURE_IVG_END]//