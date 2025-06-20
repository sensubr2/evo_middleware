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
*  Project Name        : VMEngine
*  Task/Module Name    : com.nds.core.ixtv.iXTV
*  File Name           : IXTVActionFailedException
*  Author              : Alan Mardell
*  Originated          : Alan Mardell
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   mardella  $$Date:   Mar 18 2005 15:52:38  $
*
******************************************************************************/

package com.nds.core.iXTV;

//[FEATURE_IXTV_START]//

/**
 * This exception is raised when an iXTV action fails.
 */
public class iXTVActionFailedException extends Exception
{

	public iXTVActionFailedException()
	{
		super();
	}

	public iXTVActionFailedException(String s)
	{
		super(s);
	}
}

//[FEATURE_IXTV_END]//
