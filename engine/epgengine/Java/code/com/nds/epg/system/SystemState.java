/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  SystemState.java                   					*
 *  Author              :  Surendra Singh                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with System state 			 	    *
 *  					                                    					*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * <p>
 * <code>SystemState</code> Interface gives the information about
 * System status.
 * </p>
 */

public interface SystemState {
	/**
	 * Idle State.
	 */
	public static final byte NONE = 0;

	/**
	 * Live viewing is now being initialized.
	 */
	public static final byte LIVE_INITIALIZING = 1;

	/**
	 * Live is initialized (XTV might still waiting for time/SI-info to arrive)
	 */
	public static final byte LIVE_INITIALIZED = 2;

	/**
	 * System is in Live mode.
	 */
	public static final byte LIVE_MODE = 3;

	/**
	 * Live initialization failed (fatal error)
	 */
	public static final byte LIVE_FAILED = 4;

	/**
	 * PVR is now being initialized.
	 */
	public static final byte PVR_INITIALIZING = 5;

	/**
	 * PVR is initialized (XTV might still waiting for time/SI-info to arrive,
	 * but playback from disk, for example – is already enabled)
	 */
	public static final byte PVR_INITIALIZED = 6;

	/**
	 * System is in PVR mode.
	 */
	public static final byte PVR_MODE = 7;

	/**
	 * PVR mode is disabling.
	 */
	public static final byte PVR_DISABLING = 8;

	/**
	 * Recovery state.
	 */
	public static final byte DATA_RECOVERY = 9;

	/**
	 * Recovery failed state.
	 */
	public static final byte RECOVERY_FAILED = 10;

	/**
	 * Reboot is needed to get to LIVE/PVR state again.
	 */
	public static final byte REBOOT_REQUEST = 11;

	/**
	 * System terminated.
	 */
	public static final byte TERMINATED = 12;

}
