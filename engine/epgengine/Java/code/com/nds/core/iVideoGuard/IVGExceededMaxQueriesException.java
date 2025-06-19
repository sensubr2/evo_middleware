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
*  File Name           :  IVGExceededMaxQueriesException.java
*  Author              :  Alan Mardell
*  Originated          :  Alan Mardell
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   mardella  $$Date:   Sep 15 2005 16:49:10  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * This exception will be raised when the maximum number of permitted simultaneous
 * CA queries has been exceeded.
 */

public class IVGExceededMaxQueriesException extends RuntimeException
{

	public IVGExceededMaxQueriesException()
	{
		super();
	}

	public IVGExceededMaxQueriesException( String msg )
	{
		super( msg );
	}

}
//[FEATURE_IVG_END]//