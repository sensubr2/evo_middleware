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
*  Project Name        :  iTV Engine
*  Task/Module Name    :  com.nds.core.daVinci.BatchBlit
*  File Name           :  BatchBlit.java
*  Author              :  Uvaraja P
*  Originated          :  18th July 2011
*  Description         :  This file contains the Batch Blitting implementation
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

package com.nds.core.daVinci;

/**
 * This class is used to accumulate all the hardware operations after the begin() method call
 * Once the end() method is called the accumulated operations will be executed.
 */

public class BatchBlit
{
	private static native void natBeginBatchBlit();
	
	private static native void natEndBatchBlit();
	
	/**
	* The method used to mark the beginning of	the blitting operations that has to be executed in batch.
	* Any blit calls made after this will be populated in a list and executed after the end() call from user.
	* Constrains: User should not interleave any non-blit operations wrt Graphics.
	*/

    public static void begin ()
    {
		natBeginBatchBlit();
    }

	/**
	* The method used to mark the end of the blitting operations and will result in  the execution of the populated list.
	*/

    public static void end ()
    {
		natEndBatchBlit();
    }
}

