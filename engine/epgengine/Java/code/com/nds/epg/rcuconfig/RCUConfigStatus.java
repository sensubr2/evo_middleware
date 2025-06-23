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
 *  File Name           :  RCUConfigStatus.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/**
 * <p>
 * <code>RCUConfigStatus</code> interface used to hold the RCU Config
 * status info available
 * </p>
 */
public interface RCUConfigStatus {

	/** QuickSet status */

	/**
	 * QuickSet pairing process with the specified device is successfully
	 * completed.
	 */
	public static final int SUCCESS = 0x00;

	/**
	 * QuickSet pairing process has been initiated and inprogress.
	 */
	public static final int INPROGRESS = 0x01;

	/**
	 * QuickSet pairing process is cancelled by Application/User.
	 */
	public static final int CANCELLED = 0x02;

	/**
	 * QuickSet pairing process is failed.
	 *
	 * Application is requested to cleanup the Remote state by calling
	 * {@link RCUConfigProvider#restore()} when {@link #getRestoreStatus()} is
	 * {@link #RESTORE_STATUS_UNDEF}.
	 */
	public static final int FAILURE = 0x03;

	/**
	 * QuickSet pairing process with the specified device is already configured.
	 */
	public static final int ALREADY_CONFIGURED = 0x04;

	/**
	 * QuickSet pairing process with the specified device is in restore state.
	 */
	public static final int RESTORE = 0x05;

	/** Restore status */
	/**
	 * Restore status is unknown. So Application is requested to restore the
	 * Remote state.
	 */
	public static final int RESTORE_STATUS_UNDEF = -1;

	/**
	 * Restore process has been triggered by Application.
	 */
	public static final int RESTORE_STATUS_INITIATED = 0x00;

	/**
	 * Restore is success.
	 */
	public static final int RESTORE_STATUS_SUCCESS = 0x01;

	/**
	 * Restore is failed.
	 */
	public static final int RESTORE_STATUS_FAILURE = 0x02;

	/**
	 * Method to get the status of the QuickSet functionality done.
	 * If the status retured is {@link #RESTORE}, the user should check 
	 * {@link #getRestoreStatus()} for the actual restore status. In {@link #RESTORE} mode, 
	 * the previously returned values will be invalidated and the current status refers only to the restoration of the session.
	 *
	 * @return status of the following.<br>
	 *         {@link #SUCCESS} or {@link #INPROGRESS} or {@link #CANCELLED} or
	 *         {@link #FAILURE} or {@link #ALREADY_CONFIGURED} or {@link #RESTORE}
	 */
	public int getStatus();

	/**
	 * Method to get the restore status.
	 *
	 * @return restoreStatus of the following.<br>
	 *         {@link #RESTORE_STATUS_UNDEF} or
	 *         {@link #RESTORE_STATUS_INITIATED} or
	 *         {@link #RESTORE_STATUS_SUCCESS} or
	 *         {@link #RESTORE_STATUS_FAILURE}
	 */
	public int getRestoreStatus();

	/**
	 * Method to get the extended errorId and error source
	 * @return {@link RCUConfigError}
	 */
	public RCUConfigError getRCUConfigError();
}
