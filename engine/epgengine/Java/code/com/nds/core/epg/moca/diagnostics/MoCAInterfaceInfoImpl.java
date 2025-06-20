/********************************************************************************
 *            Copyright (c) 2014          Cisco Systems                         *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPG engine                                           *
 *  Task/Module Name    :  com.nds.core.epg.moca.diagnostics                    *
 *  File Name           :  MoCAInterfaceInfoImpl.java                           *
 *  Author              :  Madesh                                               *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  This files contains the API's related to MoCA        *
 *                         Interface Info like version, GUID, Link Status       *
 *                         Frequencies, Packet Counts, Privacy etc..            *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.moca.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.moca.diagnostics.MoCAInterfaceInfo;

public class MoCAInterfaceInfoImpl implements MoCAInterfaceInfo{

	private static final int NODE_NC_TRUE=1;

	/**
	 * holds Globally Unique Identifier
	 */
	private byte[] guid;

	/**
	 * holds moca driver version
	 */
	private byte[] swVersion;

	/**
	 * hold status if stb is acting as  Network Coordinator Node or not
	 */
	private int nodeNC;

	/**
	 * holds current channel frequency in MHz
	 */
	private int chFreqMHz;

	/**
	 * holds Encryption Status,
	 * Indicates encryption is required for Moca setup
	 */
	private int encryptionMode;

	/**
	 * holds Transmitted Packet count
	 */
	private int txPktCount;

	/**
	 * holds Received Packet count
	 */
	private int rxPktCount;

	/**
	 * holds Error Packet count
	 */
	private int errPktCount;

	public MoCAInterfaceInfoImpl() throws DiagnosticsException {
		this.guid = null;
		this.swVersion = null;
		this.nodeNC = 0;
		this.chFreqMHz = 0;
		this.encryptionMode = 0;
		this.txPktCount = 0;
		this.rxPktCount = 0;
		this.errPktCount = 0;
		if (JNI.OK != natGetMoCAInterfaceInfo(this)) {
			throw new DiagnosticsException(DiagnosticsException.OPERATION_FAILED);
		}
	}

	public byte[] getGUID() {
		return guid;
	}

	public byte[] getDriverVersion() {
		return swVersion;
	}

	public boolean isNodeNC() {
		if(nodeNC==NODE_NC_TRUE){
			return true;
		}
		return false;
	}

	public int getChFreqMHz() {
		return chFreqMHz;
	}

	public int getEncryptionMode() {
		return encryptionMode;
	}

	public int getTxPktCount() {
		return txPktCount;
	}

	public int getRxPktCount() {
		return rxPktCount;
	}

	public int getErrPktCount() {
		return errPktCount;
	}

	/* native functions */
	private native int natGetMoCAInterfaceInfo(MoCAInterfaceInfo interfaceInfo);
}