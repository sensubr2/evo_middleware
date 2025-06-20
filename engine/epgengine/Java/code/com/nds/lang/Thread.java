/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  
*  File Name           :  Thread.java
*  Author              :  Steve Coul
*  Originated          :  ?
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   CoulS  $$Date:   Nov 25 2002 10:14:28  $
*
******************************************************************************/


package com.nds.lang;

/**
 * This class is used as part of the underlying implementation of 
 * <code>java.lang.Thread</code> and should not be directly accessed by 
 * application code.
 */
public class Thread
{
	/** Implementation hook for java.lang.Thread */
    public static native void sleep(int sec, int msec)  throws InterruptedException;

	/** Implementation hook for java.lang.Thread */
    public static native void wait(Object obj, int sec, int msec) throws InterruptedException;
}

