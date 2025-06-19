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
 *  File Name           :  MoCANetworkInfoImpl.java                             *
 *  Author              :  Madesh                                               *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  This files contains the API's related to MoCA        *
 *                         network like version, NC Node and Number of Node     *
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
import com.nds.epg.moca.diagnostics.MoCANetworkInfo;

public class MoCANetworkInfoImpl implements MoCANetworkInfo{

	/**
	 * holds moca network version info
	 */
	private int version;

	/**
	 * holds moca nc node id info
	 */
	private int ncNodeId;

	/**
	 * holds moca number of nodes info
	 */
	private int numberOfNodes;

	public MoCANetworkInfoImpl() throws DiagnosticsException {
		this.version = 0;
		this.ncNodeId = 0;
		this.numberOfNodes = 0;
		if (JNI.OK != natGetMoCANetworkInfo(this)) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
	}

	public int getMoCAVersionUsed() {
		return version;
	}

	public int getNCNodeId() {
		return ncNodeId;
	}

	public int getNumberOfNodes() {
		return numberOfNodes;
	}

	/* native functions */
	private native int natGetMoCANetworkInfo(MoCANetworkInfo networkInfo);
}