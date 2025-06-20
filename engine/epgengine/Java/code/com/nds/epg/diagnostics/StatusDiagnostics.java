/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  StatusDiagnostics.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * The <code>StatusDiagnostics</code> interface provides the diagnostics
 * information related status of different Tuners and status of the last
 * Callaback made.
 */
public interface StatusDiagnostics {

	/**
	 * Callback Info Type - Callback Time
	 */
	public static final byte CB_INFO_TYPE_TIME = 0;

	/**
	 * Callback Info Type - Callback Status
	 */
	public static final byte CB_INFO_TYPE_STATUS = 1;

	/**
	 * Callback Status - Callback Not Initialised
	 */
	public static final int CB_STATUS_NOT_INITIALISED = 0;

	/**
	 * Callback Status - Callback Initialised
	 */
	public static final int CB_STATUS_CALLBACK_INITIALISED = 1;

	/**
	 * Callback Status - Connected Successfully
	 */
	public static final int CB_STATUS_CONNECTED_OK = 2;

	/**
	 * Callback Status - Completed Successfully
	 */
	public static final int CB_STATUS_COMPLETED_OK = 3;

	/**
	 * Callback Status - Modem Access Error
	 */
	public static final int CB_STATUS_MODEM_ACCESS_ERROR = 4;

	/**
	 * Callback Status - Modem Reset Error
	 */
	public static final int CB_STATUS_MODEM_RESET_ERROR = 5;

	/**
	 * Callback Status - Modem No Carrier
	 */
	public static final int CB_STATUS_MODEM_NO_CARRIER = 6;

	/**
	 * Callback Status - Modem No Dial Tone
	 */
	public static final int CB_STATUS_MODEM_NO_DIALTONE = 7;

	/**
	 * Callback Status - Modem Busy
	 */
	public static final int CB_STATUS_MODEM_BUSY = 8;

	/**
	 * Callback Status - Modem No Answer
	 */
	public static final int CB_STATUS_MODEM_NO_ANSWER = 9;

	/**
	 * Callback Status - Modem Dial Error
	 */
	public static final int CB_STATUS_MODEM_DIAL_ERROR = 10;

	/**
	 * Callback Status - Invalid Protocol
	 */
	public static final int CB_STATUS_INVALID_PROTOCOL = 11;

	/**
	 * Callback Status - Link In Use
	 */
	public static final int CB_STATUS_LINK_IN_USE = 12;

	/**
	 * Callback Status - Carrier Dropped
	 */
	public static final int CB_STATUS_CARRIER_DROPPED = 13;

	/**
	 * Callback Status - Timeout Exceeded
	 */
	public static final int CB_STATUS_TIMEOUT_EXCEEDED = 14;

	/**
	 * Callback Status - Failed On Connect
	 */
	public static final int CB_STATUS_FAILED_ON_CONNECT = 15;

	/**
	 * Callback Status - Failed On Send
	 */
	public static final int CB_STATUS_FAILED_ON_SEND = 16;

	/**
	 * Callback Status - Failed On Receive
	 */
	public static final int CB_STATUS_FAILED_ON_RECEIVE = 17;

	/**
	 * Callback Status - Failed On Disconnect
	 */
	public static final int CB_STATUS_FAILED_ON_DISCONNECT = 18;

	/**
	 * Get the tuning status of the given tuner id.
	 * 
	 * @return returns the signal tuning status for a given tuner. Possible
	 *         values - LOCKED, NOT_LOCKED AND NOT_AVAILABLE.
	 * @throws InvalidParameterException 
	 *         when the tuner id is invalid.
	 * @see com.nds.epg.system.transportstream.TunerStatus
	 */
	public int getTuningStatus(byte tunerID) throws InvalidParameterException;

	/**
	 * Get tuning status of given tuner id associates with given frontEndType.
	 * 
	 * @return returns the signal tuning status for a given tuner. Possible
	 *         Values - LOCKED, NOT_LOCKED AND NOT_AVAILABLE.
	 * 
	 * @throws IllegalArgumentException
	 *             If the given tunerid or frontEndType are not supported,
	 *             Illegal Argument Exception will be thrown.
	 * 
	 * @throws DiagnosticsException
	 *             DiagnosticsException will be thrown if the operation is
	 *             failed.
	 * 
	 * @see com.nds.epg.system.transportstream.TunerStatus
	 * @see com.nds.epg.system.transportstream.frontEndType
	 */
	public int getTuningStatus(byte frontEndType, byte tunerID)
			throws DiagnosticsException;

	/**
	 * Get the callback Info (Time or Status of the last callback made)
	 * <p>
	 * Time is given as number of seconds after 01-JAN-1970
	 * 
	 * @param callbackInfoType
	 *            Type of the callback info type (CB_INFO_TYPE_TIME or
	 *            CB_INFO_TYPE_STATUS)
	 * 
	 * @throws InvalidParameterException
	 *             If callbackInfoType is not valid
	 * @throws DiagnosticsException
	 *             In case required parameter cannot be retrived
	 * 
	 * @return Time - Time is given as number of seconds after 01-JAN-1970
	 *         Status - Status will be one of the above mentioned variables
	 *         which are prefixed by CB_STATUS
	 */
	public int getCallbackInfo(byte callbackInfoType)
			throws InvalidParameterException, DiagnosticsException;
}