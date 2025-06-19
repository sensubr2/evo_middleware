/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.rcuconfig
 *  File Name           :  RCUConfigWakeupInfo.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/**
 * <p>
 * <code>RCUConfigWakeupInfo</code> interface used to hold the RCU Config
 * wake up info available
 * </p>
 */
public interface RCUConfigWakeupInfo {

	/**
	 * Wake up reason, code set selection
	 */
	public static final int REASON_CODE_SET_SELECTION = 0x00;

	/**
	 * Wake up reason, restore
	 */
	public static final int REASON_RESTORE = 0x01;

	/**
	 * Method to get the wake up reason.
	 * 
	 * @return wakeupReason can be any of the following.<br>
	 *         {@link #REASON_CODE_SET_SELECTION} or {@link #REASON_RESTORE}
	 */
	public int getReason();

	/**
	 * Method to get the key to wake up the device.
	 * 
	 * Application can use this string to display and give information for user
	 * to press specific key for wake up the remote.
	 * 
	 * @return array of String used to wake up remote..
	 */
	public String[] getKey();

	/**
	 * Additional information which may need to display to user.
	 * 
	 * @return String
	 */
	public String getInfo();
}
