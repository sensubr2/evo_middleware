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
*  File Name           :  Vm.java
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
 * This class is used to provide name/version information for the Virtual 
 * Machine build.
 */
public final 
class VM
{
	/* cannot instantiate this class */
	private
	VM()
	{
	}

	private final native static int getVmVersionStr(byte[] b);

	/**
	 * Query the name of the runtime platform.
	 *
	 * @return	String object containing platform description name.
	 */
	public static 
	String getVmName()
	{
		return "VMEngine";
	}

	/**
	 * Query the version of the runtime platform.
	 *
	 * @return	String object containing platform version description.
	 */
	public static 
	String getVmVersion()
	{
		final byte[] b = new byte[16];
		return new String(b, 0, getVmVersionStr(b));
	}
}

