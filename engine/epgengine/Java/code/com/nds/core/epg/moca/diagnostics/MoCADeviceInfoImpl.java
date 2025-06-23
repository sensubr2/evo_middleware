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
 *  File Name           :  MoCADeviceInfoImpl.java                              *
 *  Author              :  Madesh                                               *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  This files contains the API's related to MoCA        *
 *                         device like hardware and software version,           *
 *                         vendor id and version supported                      *                                                   *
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
import com.nds.epg.moca.diagnostics.MoCADeviceInfo;

public class MoCADeviceInfoImpl implements MoCADeviceInfo{

	/**
	 * holds moca hardware version
	 */
	private byte[] hwVersion;

	/**
	 * holds vendor Id
	 */
	private byte[] vendorId;

	/**
	 * holds Last Operation frequency in MHz
	 */
	private int lofFreqMHz;

	/**
	 * holds current link status
	 */
	private int linkStatus;

	/**
	 * holds moca version supported
	 * allowed values {@link #MoCAConstants.SPEC_VERSION_1_0}
	 * {@link #MoCAConstants.SPEC_VERSION_1_1}
	 * {@link #MoCAConstants.SPEC_VERSION_2_0}
	 */
	private int versionSupported;

	public MoCADeviceInfoImpl() throws DiagnosticsException {
		this.hwVersion = null;
		this.vendorId = null;
		this.lofFreqMHz = 0;
		this.linkStatus = 0;
		this.versionSupported = 0;
		if (JNI.OK != natGetMoCADeviceInfo(this)) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
	}

	public byte[] getHWVersion() {
		return hwVersion;
	}

	public byte[] getVendorId() {
		return vendorId;
	}

	public int getLOFFreqMHz() {
		return lofFreqMHz;
	}

	public int getLinkStatus() {
		return linkStatus;
	}

	public int getMoCAVersionSupported() {
		return versionSupported;
	}

	/* native functions */
	private native int natGetMoCADeviceInfo(MoCADeviceInfo deviceInfo);
}