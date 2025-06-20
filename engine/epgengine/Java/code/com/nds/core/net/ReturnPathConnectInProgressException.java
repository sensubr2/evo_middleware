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
*  Project Name        :  VmEngine
*  Task/Module Name    :  com.nds.core.net.ReturnPathActiveException
*  File Name           :  ReturnPathActiveException.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CoulS  $$Date:   Nov 08 2002 15:32:58  $
*
******************************************************************************/

package com.nds.core.net;

/**
 * This exception is raised from the <code>ReturnPathConnection</code> object when
 * an attempt is made to perform a Connect action and the Ethernet is in configuration phase and not ready yet.
 * The application should retry.
 */
public
class ReturnPathConnectInProgressException extends ReturnPathActiveException
{
	public
    ReturnPathConnectInProgressException()
	{
		super();
	}

	public
    ReturnPathConnectInProgressException( String msg )
	{
		super( msg );
	}

}
