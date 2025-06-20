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
 *  Task/Module Name		:  com.nds.epg.diagnostics
 *  File Name           	:  ModemDiagnostics.java
 *  Author              	:  SHIV KEDIA
 *  Originated          	:
 *
 ******************************************************************************
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * The <code>ModemDiagnostics</code> interface provides methods to get the
 * Modem diagnostics information.<br>
 * </br>
 */
public interface ModemDiagnostics {

	/**
	 * Modem Diagnostics Type - DOCSIS down stream channel frequency.
	 */
	public static final byte DOCSIS_DS_CHANNEL_FREQ = 36;

	/**
	 * Modem Diagnostics Type - DOCSIS up stream channel frequency.
	 */
	public static final byte DOCSIS_US_CHANNEL_FREQ = 42;

	/**
	 * Modem Diagnostics Type - DOCSIS down stream symbol rate.
	 */
	public static final byte DOCSIS_DS_SYMBOL_RATE = 38;

	/**
	 * Modem Diagnostics Type - DOCSIS up stream symbol rate.
	 */
	public static final byte DOCSIS_US_SYMBOL_RATE = 43;

	/**
	 * Modem Diagnostics Type - DOCSIS down stream QAM MODE.
	 */
	public static final byte DOCSIS_DS_QAM_MODE = 37;

	/**
	 * Modem Diagnostics Type - DOCSIS down stream signal lock status.
	 */
	public static final byte DOCSIS_DS_SIGNAL_LOCK = 39;

	/**
	 * Modem Diagnostics Type - DOCSIS down stream signal noise ratio.
	 */
	public static final byte DOCSIS_DS_SNR = 40;

	/**
	 * Modem Diagnostics Type - DOCSIS down stream packet sync.
	 */
	public static final byte DOCSIS_DS_PACKET_SYNC = 41;

	/**
	 * Modem Diagnostics Type - DOCSIS up stream transmission power.
	 */
	public static final byte DOCSIS_US_TX_POWER = 44;

	/**
	 * Modem Diagnostics Type - DOCSIS up stream modulation profile.
	 */
	public static final byte DOCSIS_US_MODULATION_PROFILE = 45;

	/**
	 * Modem Diagnostics Type - DOCSIS up stream UCID [upstream chennal
	 * identifier].
	 */
	public static final byte DOCSIS_US_UCID = 46;

	/**
	 * Down stream QAM modulation modes.[One of the return parameters of
	 * interface getQAMMode(DOCSIS_DS_QAM_MODE) ]
	 */
	/**
	 * QAM mode undefined.
	 */
	public static final byte DVB_QAM_UNDEFINED = 0;

	/**
	 * QAM mode QAM16
	 */
	public static final byte DVB_QAM16 = 1;

	/**
	 * QAM mode QAM32
	 */
	public static final byte DVB_QAM32 = 2;

	/**
	 * QAM mode QAM64
	 */
	public static final byte DVB_QAM64 = 3;

	/**
	 * QAM mode QAM128
	 */
	public static final byte DVB_QAM128 = 4;

	/**
	 * QAM mode QAM256
	 */
	public static final byte DVB_QAM256 = 5;

	/*
	 * Cable Modem signal lock and packet SYNC status
	 */
	public static final byte CABLE_MODEM_STATUS_RANGING = 0;

	public static final byte CABLE_MODEM_STATUS_REGISTERING = 1;

	public static final byte CABLE_MODEM_STATUS_REGISTERED = 2;

	/**
	 * Method can be used to get the channel frequency information . The
	 * diagnostics type for which the channel frequency information is required
	 * should be specified as the input parameter.
	 * 
	 * @param diagType
	 *            Parameter should be one of the:
	 *            {@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_DS_CHANNEL_FREQ}
	 *            or
	 *            {@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_US_CHANNEL_FREQ}
	 * @return the channel frequency based on the acquisation source passed by
	 *          Application.
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public long getChannelFrequency(int diagType)
			throws InvalidParameterException, DiagnosticsException;

	/**
	 * Method can be used to get the symbol rate information . The diagnostics
	 * type for which the symbol rate is required should be specified as the
	 * input parameter.
	 * 
	 * @param diagType
	 *            Parameter should be one of the:
	 *            {@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_DS_SYMBOL_RATE}
	 *            or
	 *            {@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_US_SYMBOL_RATE}
	 * @return the symbol rate based on the acquisation source passed by
	 *          Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public long getSymbolRate(int diagType) throws InvalidParameterException,
			DiagnosticsException;

	/**
	 * Method can be used to get the QAM mode information . The diagnostics type
	 * for which the QAM mode is required should be specified as the input
	 * parameter.
	 * 
	 * @param diagType
	 *            Parameter should be:
	 *            {@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_DS_QAM_MODE}
	 * @return the QAM mode based on the acquisation source passed by
	 *          application. Return value will be one of :
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#DVB_QAM_UNDEFINED}or
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#DVB_QAM16} or
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#DVB_QAM32} or
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#DVB_QAM64} or
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#DVB_QAM128} or
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#DVB_QAM256} 
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public int getQAMMode(int diagType) throws InvalidParameterException,
			DiagnosticsException;

	/**
	 * Method can be used to get the signal Lock status information . The
	 * diagnostics type for which the signal Lock status is required should be
	 * specified as the input parameter.
	 * 
	 * @param diagType
	 *            Parameter should be:
	 *            {@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_DS_SIGNAL_LOCK}
	 * @return the signal Lock status one of the :
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#CABLE_MODEM_STATUS_RANGING}
	 *          or
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#CABLE_MODEM_STATUS_REGISTERING}
	 *          or
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#CABLE_MODEM_STATUS_REGISTERED}
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public int getSignalLockStatus(int diagType)
			throws InvalidParameterException, DiagnosticsException;

	/**
	 * Method can be used to get the SNR [Signal noise ratio] information . The
	 * diagnostics type for which the SNR information is required should be
	 * specified as the input parameter.
	 * 
	 * @param diagType
	 *            Parameter should be :{@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_DS_SNR}
	 * @return the SNR information based on the acquisation source passed by
	 *          Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public int getSNR(int diagType) throws InvalidParameterException,
			DiagnosticsException;

	/**
	 * Method can be used to get the packet sync status information . The
	 * diagnostics type for which the packet sync status is required should be
	 * specified as the input parameter.
	 * 
	 * @param diagType
	 *            Parameter should be :{@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_DS_PACKET_SYNC}
	 * @return the signal packet sync one of the
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#CABLE_MODEM_STATUS_RANGING}
	 *          or
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#CABLE_MODEM_STATUS_REGISTERING}
	 *          or
	 *          {@link com.nds.epg.diagnostics.ModemDiagnostics#CABLE_MODEM_STATUS_REGISTERED}
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public int getPacketSyncStatus(int diagType)
			throws InvalidParameterException, DiagnosticsException;

	/**
	 * Method can be used to get the modulation profile information . The
	 * diagnostics type for which the modulation profile is required should be
	 * specified as the input parameter.
	 * 
	 * @param diagType
	 *            Parameter should be :
	 *            {@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_US_MODULATION_PROFILE}
	 * @return the modulation profile based on the acquisation source passed by
	 *          Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public long getModulationProfile(int diagType)
			throws InvalidParameterException, DiagnosticsException;

	/**
	 * Method can be used to get the transmission power information . The
	 * diagnostics type for which the transmission power is required should be
	 * specified as the input parameter.
	 * 
	 * @param diagType
	 *            Parameter should be:
	 *            {@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_US_TX_POWER}
	 * @return the transmission power based on the acquisation source passed by
	 *          Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public int getTransmissionPower(int diagType)
			throws InvalidParameterException, DiagnosticsException;

	/**
	 * Method can be used to get the UCID [upstream channel identifier]
	 * information . The diagnostics type for which the UCID is required should
	 * be specified as the input parameter.
	 * 
	 * @param diagType
	 *            Parameter should be:{@link com.nds.epg.diagnostics.ModemDiagnostics#DOCSIS_US_UCID}
	 * @return the UCID based on the acquisation source passed by Application
	 * @throws InvalidParameterException
	 *             If passed parameter diagType is Invaild
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 */
	public long getUCID(int diagType) throws InvalidParameterException,
			DiagnosticsException;
}
