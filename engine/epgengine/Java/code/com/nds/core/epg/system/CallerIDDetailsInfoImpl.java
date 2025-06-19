/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  CallerIDDetailsInfoImpl.java
 *  Author              :  Venkata G
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $Author:   Venkata G  $Date:   Sep 06 2008 09:43:00  $
 *
 ******************************************************************************/
 //[FEATURE_CALLER_ID_SUPPORT_START]//
package com.nds.core.epg.system;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.CallerIDDetailsInfo;

/**
 * The object of this type is created at the time purchasing a PPV event. This
 * object can be used to get information about the purchase.
 */
public class CallerIDDetailsInfoImpl implements CallerIDDetailsInfo{

	/* Name of the Caller */
	private byte[] name;

	/* Number of the Caller */
	private byte[] number;

	/* Session ID */
	private int sessionTag;

	/* Time of Call */
	private int mesageTime;
	
	/* Flags */
	private int flags;

	public CallerIDDetailsInfoImpl()
	 {
		this.name = new byte[MAX_CALLER_ID_NAME_SIZE];
		this.number = new byte[TELEPHONE_NUMBER_SIZE];
		this.sessionTag = JNI.ERROR;
		this.mesageTime = JNI.ERROR;
		this.flags = JNI.ERROR;

		natGetCallerIDDetailsInfo(this);		
	}

	/**
	 * Get the SessionTag of Current Call
	 * @return SessionTag
	 */
	public int getSessionTag()
	{
		return this.sessionTag;
	}

	/**
	 * Get the MesageTime of Current Call
	 * @return MesageTime
	 */
	public int getMesageTime()
	{
		return this.mesageTime;
	}

	/**
	 * Get the Name of the Caller
	 * @return Name
	 */
	public byte[] getName()
	{
		return this.name;
	}

	/**
	 * Get the Number of the Caller
	 * @return Number
	 */
	public byte[] getNumber()
	{
		return this.number;
	}

	/**
	 * Get the Flags
	 * @return Flags
	 */
	public int getFlags()
	{
		return this.flags;
	}

	 private static native int   natGetCallerIDDetailsInfo(CallerIDDetailsInfoImpl callerIDDetailsInfo);
}
 //[FEATURE_CALLER_ID_SUPPORT_END]//
 
