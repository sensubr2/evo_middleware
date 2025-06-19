//[FEATURE_CABLE_VOD_START] || [FEATURE_IP_VOD_START]//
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
 *  Project Name        :  vod over Cable
 *  Task/Module Name    :  com.nds.core.vod.VODDiagnostics class
 *  File Name           :  VODDiagnostics.java
 *  Author              :  Senapathy T
 *  Originated          :  Senapahty T,  Aug 1, 2008
 *
 ******************************************************************************/
package com.nds.core.vod;

/**
 * The <code>VODDiagnostics</code> class provides methods to get the
 * diagnostics information that are related to VOD.<br>
 * </br>
 */
public class VODDiagnostics {

	/***************************************************************************
	 * These values should be in synch with VOD_DIAGNOSTICS_TYPE in
	 * voddiagnostics.c
	 **************************************************************************/

	/* 1 */private static final int SRM_SESSION_ID = 1;

	/* 2 */private static final int CONTROL_SESSION_ID = 2;

	/* 3 */private static final int TUNING_FREQUENCY = 3;

	/* 4 */private static final int SYMBOL_RATE = 4;

	/* 5 */private static final int MODULATION_MODE = 5;

	/* 6 */private static final int SERVICE_ID = 6;

	/* 7 */private static final int TRANSPORT_STREAM_ID = 7;

	/* 8 */private static final int LAST_SRM_SESSION_STATUS = 8;

	/* 9 */private static final int LAST_CONTROL_SESSION_STATUS = 9;

	/* 10 */private static final int SESSION_START_TIME = 10;

	/* 11 */private static final int SESSION_END_TIME = 11;

	/* 12 */private static final int SESSION_FAILURES_COUNT = 12;

	/** ********************************************************* */
	/* Session ID Lenght */
	private static final int SESSION_ID_LENGTH = 25;

	/**********************Native method*******************************/
	private native static int getDiagnosticsData(int type, Object data);

	/*********static java methods to get VOD diagnostics information***/

	/**
	 * Method to get the value of 'controlSessionID'.
	 * 
	 * @return Value for property 'controlSessionID'.
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static byte[] getControlSessionID() throws VODException {
		int ret;
		final byte[] controlSessionID = new byte[SESSION_ID_LENGTH];

		ret = getDiagnosticsData(CONTROL_SESSION_ID, controlSessionID);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}
		return controlSessionID;
	}

	/**
	 * Method to get the value of 'SRMSessionID'.
	 * 
	 * @return Value for property 'SRMSessionID'.
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static byte[] getSRMSessionID() throws VODException {
		int ret;
		final byte[] srmSessionID = new byte[SESSION_ID_LENGTH];

		ret = getDiagnosticsData(SRM_SESSION_ID, srmSessionID);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}
		return srmSessionID;
	}

	/**
	 * Method to get the value of 'LastSRMSessionStatus'.
	 * 
	 * @return Value for property 'lastSRMSessionStatus'.
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static int getLastSRMSessionStatus() throws VODException {
		int ret;
		final Integer lastSRMSessionStatus = new Integer(0);

		ret = getDiagnosticsData(LAST_SRM_SESSION_STATUS, lastSRMSessionStatus);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}

		return lastSRMSessionStatus.intValue();
	}

	/**
	 * Method to get the value of 'LastControlSessionStatus'.
	 * 
	 * @return Value for property 'lastControlSessionStatus'.
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static int getLastControlSessionStatus() throws VODException {
		int ret;
		final Integer lastControlSessionStatus = new Integer(0);

		ret = getDiagnosticsData(LAST_CONTROL_SESSION_STATUS,
				lastControlSessionStatus);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}

		return lastControlSessionStatus.intValue();
	}

	/**
	 * Method to get the value of 'SessionStartTimeandDate'.
	 * 
	 * @return Value for property 'sessionStartTime' [ANSI time].
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static long getLastSessionStartTime() throws VODException {
		int ret;
		final Long sessionStartTime = new Long(0);

		ret = getDiagnosticsData(SESSION_START_TIME, sessionStartTime);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}

		return sessionStartTime.longValue();
	}

	/**
	 * Method to get the value of 'sessionEndTimeandDate'.
	 * 
	 * @return Value for property 'sessionEndTime'[ANSI time].
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static long getLastSessionEndTime() throws VODException {
		int ret;
		final Long sessionEndTime = new Long(0);

		ret = getDiagnosticsData(SESSION_END_TIME, sessionEndTime);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}

		return sessionEndTime.longValue();
	}

	/**
	 * Method to get the value of 'sessionFailuresCount'.
	 * 
	 * @return Value for property 'sessionFailuresCount'.
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static long getSessionFailuresCount() throws VODException {
		int ret;
		final Long sessionFailuresCount = new Long(0);

		ret = getDiagnosticsData(SESSION_FAILURES_COUNT, sessionFailuresCount);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}

		return sessionFailuresCount.longValue();
	}

	/**
	 * Method to get the value of 'modulationMode'.
	 * 
	 * @return Value for property 'modulationMode'.
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static int getModulationMode() throws VODException {

		int ret;

		final Integer modulationMode = new Integer(0);

		ret = getDiagnosticsData(MODULATION_MODE, modulationMode);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}

		return modulationMode.intValue();
	}

	/**
	 * Method to get the value of 'frequency'.
	 * 
	 * @return Value for property 'frequency'.
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static long getFrequency() throws VODException {
		int ret;

		final Long frequency = new Long(0);

		ret = getDiagnosticsData(TUNING_FREQUENCY, frequency);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}

		return frequency.longValue();
	}

	/**
	 * Method to get the value of 'symbolrate'.
	 * 
	 * @return Value for property 'symbolrate'.
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static long getSymbolrate() throws VODException {
		int ret;

		final Long symbolRate = new Long(0);

		ret = getDiagnosticsData(SYMBOL_RATE, symbolRate);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}

		return symbolRate.longValue();
	}

	/**
	 * Method to get the value of 'transportStreamID'.
	 * 
	 * @return Value for property 'transportStreamID'.
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static int getTransportStreamID() throws VODException {
		int ret;

		final Integer transportStreamID = new Integer(0);

		ret = getDiagnosticsData(TRANSPORT_STREAM_ID, transportStreamID);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}

		return transportStreamID.intValue();
	}

	/**
	 * Method to get the value of 'serviceID'.
	 * 
	 * @return Value for property 'serviceID'.
	 * 
	 * @throws VODException
	 *             When diagnostic info is not availible
	 */
	public static int getServiceID() throws VODException {
		int ret;

		final Integer serviceID = new Integer(0);

		ret = getDiagnosticsData(SERVICE_ID, serviceID);

		if (ret != 0) {
			throw new VODException(VODException.VOD_DIAGNOSTICS_NOT_AVAILIBLE);
		}

		return serviceID.intValue();
	}
}
//[FEATURE_CABLE_VOD_END]//
