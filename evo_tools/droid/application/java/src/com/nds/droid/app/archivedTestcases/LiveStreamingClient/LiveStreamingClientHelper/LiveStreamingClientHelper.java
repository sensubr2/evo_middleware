/*****************************************************************************
 *  Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  LiveStreaming
 *  File Name               :  LiveStreamingClientHelper.java
 *  Author                  :  Asif Kamal
 *	Date					:  01/15/2014
 *****************************************************************************
 */

package com.nds.droid.app.testcases.LiveStreamingClient.LiveStreamingClientHelper;

import com.nds.epg.diagnostics.DRMDiagnostics;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.epg.videoguard.SACStatus;

public class LiveStreamingClientHelper {
	private DiagnosticsManager diagnosticsManager = null;
	private DRMDiagnostics drmDiagnostics = null;
	private SACStatus sacStatus = null;
	
	/**
	 * @return {@link SACStatus}
	 * @throws DiagnosticsException
	 */
	public SACStatus getSacStatus() throws DiagnosticsException {
			diagnosticsManager = DiagnosticsManager.getInstance();
			drmDiagnostics = diagnosticsManager.getDRMDiagnostics();
			sacStatus = drmDiagnostics.getSACStatus();
			return sacStatus;
	}
}
