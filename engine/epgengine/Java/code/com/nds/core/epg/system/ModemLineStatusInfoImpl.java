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
 *  File Name           :  ModemLineStatusInfoImpl.java
 *  Author              :  Venkata G
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $Author:   Venkata G  $Date:   Sep 06 2008 09:53:00  $
 *
 ******************************************************************************/
 //[FEATURE_CALLER_ID_SUPPORT_START]//
package com.nds.core.epg.system;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.ModemLineStatusInfo;

/**
 * The interface <code>ModemLineStatusInfo</code> Contains the information about the Modem line status details,
 * from which application can retrieve the Modem line status values
 */
public class ModemLineStatusInfoImpl implements ModemLineStatusInfo {

	/* Modem Line Status */
	private int lineStatus;

	/* Session ID */
	private int sessionTag;

	/**
	 * Constructs an <code>ModemLineStatusInfoImpl</code> object with default values
	 */
	public ModemLineStatusInfoImpl() {
		/* Initialise attributes to default values */
		this.lineStatus		= JNI.ERROR;
		this.sessionTag	= JNI.ERROR;

		natGetModemLineStatusInfo(this);		
	}	
	
	/**
	 * Get the Cuurent Modem Line Status
	 * @return ModemLineStatus
	 */
	public int getModemLineStatus()
	{
		return this.lineStatus;	
	}
	
	/**
	 * Get the session Tag of Current call
	 * @return session Tag
	 */
	public int getSessionTag()
	{
		return this.sessionTag;
	}

	 private static native int   natGetModemLineStatusInfo(ModemLineStatusInfoImpl modemLineStatusInfo);
}
 //[FEATURE_CALLER_ID_SUPPORT_END]//
 
