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
*  Project Name        : Karaoke
*  Task/Module Name    : com.nds.core.karaokeManager
*  File Name           : KaraokeActionFailedException
*  Author              : briju mohan
*  Originated          :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
package com.nds.core.karaokeManager;

/**
 * This exception is raised when any Karaoke action fails.
 */

public class KaraokeActionFailedException extends Exception
{

	public KaraokeActionFailedException()
	{
		super();
	}

	public KaraokeActionFailedException(String s)
	{
		super(s);
	}
}
