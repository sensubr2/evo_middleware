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
 *  File Name           :  CallerIDDetailsInfo.java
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
package com.nds.epg.system;

/**
 * The interface <code>CallerIDDetailsInfo</code> Contains the information about the Caller ID details,
 * from which application can retrieve the Caller ID values
 */
public interface CallerIDDetailsInfo {

	/* Maxium size for caller name */
	public static final int MAX_CALLER_ID_NAME_SIZE = 30;	
	
	/* Maxium size for telephone  number */
	public static final int TELEPHONE_NUMBER_SIZE = 20;
	
	/**
	 * Get the SessionTag of Current Call
	 * @return SessionTag
	 */
	public int getSessionTag();

	/**
	 * Get the MesageTime of Current Call
	 * @return MesageTime
	 */
	public int getMesageTime();

	/**
	 * Get the Name of the Caller
	 * @return Name
	 */
	public byte[] getName();

	/**
	 * Get the Number of the Caller
	 * @return Number
	 */
	public byte[] getNumber();

	/**
	 * Get the Flags
	 * @return Flags
	 */
	public int getFlags();
	
}
