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
 *  File Name           :  ModemLineStatusInfo.java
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
package com.nds.epg.system;

/**
 * The interface <code>ModemLineStatusInfo</code> Contains the information about the Modem line status details,
 * from which application can retrieve the Modem line status values
 */
public interface ModemLineStatusInfo {

	/**
	 * Get the session Tag of Current call
	 * @return session Tag
	 */
	public int getSessionTag();

	/**
	 * Get the Cuurent Modem Line Status
	 * @return ModemLineStatus
	 */
	public int getModemLineStatus();
	
}
