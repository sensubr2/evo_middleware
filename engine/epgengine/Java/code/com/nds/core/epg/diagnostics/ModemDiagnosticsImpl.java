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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  com.nds.core.epg.diagnostics
 *  File Name           	:  ModemDiagnosticsImpl.java
 *  Author              	:  SHIV KEDIA
 *  Originated          	:
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.ModemDiagnostics;

/**
 * The <code>ModemDiagnosticsimpl</code> interface provides methods to get the
 * Modem diagnostics information.<br>
 * </br>
 */
public final class ModemDiagnosticsImpl implements ModemDiagnostics {

	/**
	 * Method can be used to get the channel frequency information . The
	 * diagnostics type for which the channel frequency information is required
	 * should be specified as the input parameter.
	 * 
	 * @param diagType:parameter
	 *            should be [DOCSIS_DS_CHANNEL_FREQ/DOCSIS_US_CHANNEL_FREQ]
	 * 
	 * @returns the channel frequency based on the acquisation source passed by
	 *          Application.
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public long getChannelFrequency(final int diagType)
			throws InvalidParameterException, DiagnosticsException {
		if ((diagType != ModemDiagnostics.DOCSIS_DS_CHANNEL_FREQ)
				&& (diagType != ModemDiagnostics.DOCSIS_US_CHANNEL_FREQ)) {
			throw new InvalidParameterException(0, "Invalid Diagnostics Type");
		}
		final long channelFreq = natGetModemDiagnosticsLong(diagType);
		if (channelFreq < 0) {
			throw new DiagnosticsException(0, "Get channel frequency failed");
		}
		return channelFreq;
	}

	/**
	 * Method can be used to get the symbol rate information . The diagnostics
	 * type for which the symbol rate is required should be specified as the
	 * input parameter.
	 * 
	 * @param diagType:parameter
	 *            should be one of the
	 *            DOCSIS_DS_SYMBOL_RATE/DOCSIS_US_SYMBOL_RATE.
	 * @returns the symbol rate based on the acquisation source passed by
	 *          Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public long getSymbolRate(final int diagType) throws InvalidParameterException,
			DiagnosticsException {
		if ((diagType != ModemDiagnostics.DOCSIS_DS_SYMBOL_RATE)
				&& (diagType != ModemDiagnostics.DOCSIS_US_SYMBOL_RATE)) {
			throw new InvalidParameterException(0, "Invalid Diagnostics Type");
		}
		final long symbolRate = natGetModemDiagnosticsLong(diagType);
		if (symbolRate < 0) {
			throw new DiagnosticsException(0, "Get symbol rate failed");
		}
		return symbolRate;
	}

	/**
	 * Method can be used to get the QAM mode information . The diagnostics type
	 * for which the QAM mode is required should be specified as the input
	 * parameter.
	 * 
	 * @param diagType:parameter
	 *            should be DOCSIS_DS_QAM_MODE.
	 * @returns the QAM mode based on the acquisation source passed by
	 *          Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public int getQAMMode(final int diagType) throws InvalidParameterException,
			DiagnosticsException {
		if (diagType != ModemDiagnostics.DOCSIS_DS_QAM_MODE) {
			throw new InvalidParameterException(0, "Invalid Diagnostics Type");
		}
		final int qamMode = natGetModemDiagnosticsInteger(diagType);
		if (qamMode < 0) {
			throw new DiagnosticsException(0, "Get QAM mode failed");
		}
		return qamMode;
	}

	/**
	 * Method can be used to get the signal Lock status information . The
	 * diagnostics type for which the signal Lock status is required should be
	 * specified as the input parameter.
	 * 
	 * @param diagType:parameter
	 *            should be DOCSIS_DS_SIGNAL_LOCK.
	 * @returns the signal Lock status based on the acquisation source passed by
	 *          Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public int getSignalLockStatus(final int diagType)
			throws InvalidParameterException, DiagnosticsException {
		if (diagType != ModemDiagnostics.DOCSIS_DS_SIGNAL_LOCK) {
			throw new InvalidParameterException(0, "Invalid Diagnostics Type");
		}
		final int lockStatus = natGetModemDiagnosticsInteger(diagType);
		if (lockStatus < 0) {
			throw new DiagnosticsException(0, "Get lock status failed");
		}
		return lockStatus;
	}

	/**
	 * Method can be used to get the SNR [Signal noise ratio] information . The
	 * diagnostics type for which the SNR information is required should be
	 * specified as the input parameter.
	 * 
	 * @param diagType:parameter
	 *            should be DOCSIS_DS_SNR.
	 * @returns the SNR information based on the acquisation source passed by
	 *          Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public int getSNR(final int diagType) throws InvalidParameterException,
			DiagnosticsException {
		if (diagType != ModemDiagnostics.DOCSIS_DS_SNR) {
			throw new InvalidParameterException(0, "Invalid Diagnostics Type");
		}
		final int snr = natGetModemDiagnosticsInteger(diagType);
		if (snr < 0) {
			throw new DiagnosticsException(0, "Get signal noise ration failed");
		}
		return snr;
	}

	/**
	 * Method can be used to get the packet sync status information . The
	 * diagnostics type for which the packet sync status is required should be
	 * specified as the input parameter.
	 * 
	 * @param diagType
	 *            Parameter should be DOCSIS_DS_PACKET_SYNC.
	 * @returns the signal packet sync based on the acquisation source passed by
	 *          Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public int getPacketSyncStatus(final int diagType)
			throws InvalidParameterException, DiagnosticsException {
		if (diagType != ModemDiagnostics.DOCSIS_DS_PACKET_SYNC) {
			throw new InvalidParameterException(0, "Invalid Diagnostics Type");
		}
		final int packetSync = natGetModemDiagnosticsInteger(diagType);
		if (packetSync < 0) {
			throw new DiagnosticsException(0, "Get packet SYNC failed");
		}
		return packetSync;
	}

	/**
	 * Method can be used to get the modulation profile information . The
	 * diagnostics type for which the modulation profile is required should be
	 * specified as the input parameter.
	 * 
	 * @param diagType
	 *            Parameter should be DOCSIS_US_MODULATION_PROFILE.
	 * @returns the modulation profile based on the acquisation source passed by
	 *          Application.
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild.
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public long getModulationProfile(final int diagType)
			throws InvalidParameterException, DiagnosticsException {
		if (diagType != ModemDiagnostics.DOCSIS_US_MODULATION_PROFILE) {
			throw new InvalidParameterException(0, "Invalid Diagnostics Type");
		}
		final long modeProfile = natGetModemDiagnosticsLong(diagType);
		if (modeProfile < 0) {
			throw new DiagnosticsException(0, "Get modulation profile failed");
		}
		return modeProfile;
	}

	/**
	 * Method can be used to get the transmission power information . The
	 * diagnostics type for which the transmission power is required should be
	 * specified as the input parameter.
	 * 
	 * @param diagType:parameter
	 *            should be DOCSIS_US_TX_POWER.
	 * @returns the transmission power based on the acquisation source passed by
	 *          Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public int getTransmissionPower(final int diagType)
			throws InvalidParameterException, DiagnosticsException {
		if (diagType != ModemDiagnostics.DOCSIS_US_TX_POWER) {
			throw new InvalidParameterException(0, "Invalid Diagnostics Type");
		}
		final int txPower = natGetModemDiagnosticsInteger(diagType);
		if (txPower < 0) {
			throw new DiagnosticsException(0, "Get transmission power failed");
		}
		return txPower;
	}

	/**
	 * Method can be used to get the UCID [upstream channel identifier]
	 * information . The diagnostics type for which the UCID is required should
	 * be specified as the input parameter.
	 * 
	 * @param diagType:parameter
	 *            should be DOCSIS_US_UCID.
	 * @returns the UCID based on the acquisation source passed by Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public long getUCID(final int diagType) throws InvalidParameterException,
			DiagnosticsException {
		if (diagType != ModemDiagnostics.DOCSIS_US_UCID) {
			throw new InvalidParameterException(0, "Invalid Diagnostics Type");
		}
		final long ucID = natGetModemDiagnosticsLong(diagType);
		if (ucID < 0) {
			throw new DiagnosticsException(0,
					"Get upstream channel identifier failed");
		}
		return ucID;
	}

	/* Native functions */

	/**
	 * This native method retrive the diagnostics information for Modem as a
	 * long parameters
	 * 
	 * @param diagType
	 *            Requested diagnostics info type
	 * 
	 * @return requested diagnostics info as long parameter.
	 */
	 private static native long natGetModemDiagnosticsLong(
			int diagType);

	/**
	 * This native method retrive the diagnostics information for Modem as a int
	 * parameters
	 * 
	 * @param diagType
	 *            Requested diagnostics info type
	 * 
	 * @return requested diagnostics info as int parameter.
	 */
	 private static native int natGetModemDiagnosticsInteger(
			int diagType);
}
