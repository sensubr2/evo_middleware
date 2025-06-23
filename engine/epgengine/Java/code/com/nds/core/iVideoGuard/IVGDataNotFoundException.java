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
*  File Name           :  IVGDataNotFoundException.java
*  Author              :  Alan Mardell
*  Originated          :  Alan Mardell
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   mardella  $$Date:   Sep 15 2005 16:49:04  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * This exception is raised when a supplied CA query URI string is not known by the verifier.
 */

public class IVGDataNotFoundException extends RuntimeException
{

	public IVGDataNotFoundException()
	{
		super();
	}

	public IVGDataNotFoundException( String msg )
	{
		super( msg );
	}

}
//[FEATURE_IVG_END]//