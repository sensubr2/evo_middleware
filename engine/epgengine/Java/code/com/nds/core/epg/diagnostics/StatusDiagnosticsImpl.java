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
 *  Task/Module Name    :  com.nds.core.epg.diagnostics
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

package com.nds.core.epg.diagnostics;

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.StatusDiagnostics;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamManager;

/**
 * The implementation of <code>StatusDiagnostics</code> interface provides
 * methods to get all the diagnostics information
 */

public final class StatusDiagnosticsImpl implements StatusDiagnostics {

	/**
	 * Get the tuning status of the given tuner id.
	 * 
	 * @return returns the signal tuning status for a given tuner. Possible
	 *         values - LOCKED, NOT_LOCKED AND NOT_AVAILABLE.
	 * @throws InvalidParameterException
	 *             when the tuner id is invalid.
	 * @see com.nds.epg.system.transportstream.TunerStatus
	 */
	public int getTuningStatus(final byte tunerID) throws InvalidParameterException {

		int tuningStatus = JNI.ERROR;
		byte frontendtype = (byte) ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getEntryType();

		switch (frontendtype) {

		case TransportStream.TS_TYPE_SATELLITE:
			frontendtype = FrontEndType.SATELLITE;
			break;
		case TransportStream.TS_TYPE_CABLE:
			frontendtype = FrontEndType.CABLE;
			break;
		case TransportStream.TS_TYPE_IP:
			frontendtype = FrontEndType.IP;
			break;
		case TransportStream.TS_TYPE_TERRESTRIAL:
		case TransportStream.TS_TYPE_TERRESTRIAL_2:
			frontendtype = FrontEndType.TERRESTRIAL;
			break;
		default:
			throw new InvalidParameterException(0, "Invalid front end type");
		}
		try {
			tuningStatus = getTuningStatus(frontendtype, tunerID);
		} catch (DiagnosticsException e) {
			throw new InvalidParameterException(0, "Operation Failed");
		}
		return tuningStatus;
	}

	/**
	 * Get the tuning status of the given tuner id.
	 * 
	 * @return returns the signal tuning status for a given tuner. Possible
	 *         values - LOCKED, NOT_LOCKED AND NOT_AVAILABLE.
	 * @throws InvalidParameterException
	 *             when the tuner id is invalid.
	 * @see com.nds.epg.system.transportstream.TunerStatus
	 */
	public int getTuningStatus(final byte frontEndType,final byte tunerID)
			throws DiagnosticsException {

		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID >= TransportStreamManager.MAX_TUNERS)) {
			throw new IllegalArgumentException("Invalid tuner id");
		}
		if ((frontEndType < FrontEndType.SATELLITE)
				|| (frontEndType > FrontEndType.TERRESTRIAL)) {
			throw new IllegalArgumentException("Invalid front-end type");
		}
		int tuningStatus = JNI.ERROR;
		tuningStatus = natGetTuningStatus(frontEndType, tunerID);
		if (tuningStatus < 0) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return tuningStatus;
	}

	/**
	 * Get the callback Info (Time or Status of the last callback made)
	 * <p>
	 * Time is given as number of seconds after 01-JAN-1970
	 * 
	 * @param callbackInfoType
	 *            Type of the callback info type (<code>CB_INFO_TYPE_TIME</code>
	 *            or <code>CB_INFO_TYPE_STATUS</code>)
	 * 
	 * @throws InvalidParameterException
	 *             If callbackInfoType is not valid
	 * @throws DiagnosticsException
	 *             In case required parameter cannot be retrived
	 * 
	 * @return Time - Time is given as number of seconds after 01-JAN-1970
	 *         Status - Status will be one of the variables mentioned in the
	 *         interface <code>StatusDiagnostics</code> which are prefixed by
	 *         <code>CB_STATUS</code>
	 */
	public int getCallbackInfo(final byte callbackInfoType)
			throws InvalidParameterException, DiagnosticsException {

		if ((callbackInfoType < CB_INFO_TYPE_TIME)
				|| (callbackInfoType > CB_INFO_TYPE_STATUS)) {
			throw new InvalidParameterException(0, "Invalid Callback Type");
		}

		int callbackInfo = JNI.ERROR;
		callbackInfo = natGetCallbackInfo(callbackInfoType);
		if (callbackInfo < 0) {
			throw new DiagnosticsException(0, "Get Callback Info Failed");
		}
		return callbackInfo;
	}

	/* Native functions */

	/**
	 * This native method retrive the status of the tuner
	 * 
	 * @param tunerID
	 *            Tuner ID
	 * 
	 * @return Status of the tuner
	 */
	private static native int natGetTuningStatus(byte fronendtype, byte tunerID);

	/**
	 * This native method populates the callback info (time and status)
	 * 
	 * @param callbackInfo
	 *            Type of the callback info (time or status)
	 * 
	 * @return callback time or status depending on parameter
	 */
	 private static native int natGetCallbackInfo(byte callbackInfo);

}