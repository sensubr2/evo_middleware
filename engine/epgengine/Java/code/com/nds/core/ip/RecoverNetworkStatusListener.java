/*****************************************************************************
 *
 *  Copyright 2019 Synamedia, All rights reserved
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.ip
 *  File Name           :  RecoverNetworkStatusListener.java
 *  Author              :  Jai Patel
 *  Originated          :  19/07/2019
 *
 ******************************************************************************/
package com.nds.core.ip;

/**
 * <p>
 * <code>RecoverNetworkStatusListener</code> Interface provide method to notify
 * Application about status of network recovery.
 * </p>
 *
 */
public interface RecoverNetworkStatusListener {

	/**
	 * Constant used to indicate success of network recovery.
	 */
	public static final int SUCCESS = 0;

	/**
	 * Constant used to indicate unknown failure.
	 */
	public static final int FAILURE_REASON_UNKNOWN = 1;

	/**
	 * Constant used to indicate lnb switch off failure.
	 */
	public static final int FAILURE_REASON_LNB_OFF = 100;

	/**
	 * Constant used to indicate lnb switch on failure.
	 */
	public static final int FAILURE_REASON_LNB_ON = 101;

	/**
	 * Constant used to indicate failure during trying to reset the ip interface
	 */
	public static final int FAILURE_REASON_IP_INTERFACE_RESET = 200;

	/**
	 * Constant used to indicate failure during trying to renew IP
	 */
	public static final int FAILURE_REASON_IP_RENEWAL = 201;

	/**
	 * Method to notify the network recovery status.
	 *
	 * @param status
	 */
	public void notifyRecoverNetworkStatus(int status);

}
