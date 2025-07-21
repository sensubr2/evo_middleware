/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  LiveStreaming
 *  File Name           :  MGWDiscoverabilityTestcase1.java
 *  Author              :  rameshbabu p
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.LiveStreamingServer.MGW_Discoverability;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.epg.diagnostics.MediaGatewayDiagnostics;

/* TestCase Description - This test case runs in MGW and it Checks whether Media Gateway services 
 * are hosted in MGW */

public class MGWDiscoverabilityTestcase1 extends TestCase {

	private DiagnosticsManager diagmgr;
	private boolean testresult;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		diagmgr = DiagnosticsManager.getInstance();
		return true;
	}

	public void execute() {
		try {
			MediaGatewayDiagnostics di = diagmgr.getMediaGatewayDiagnostics();

			if(di.getHostingStatus() == MediaGatewayDiagnostics.HOSTING_STATUS_HOSTED)
			{
				testresult = true;
			}
			TestLog.info("MGWDiscoverabilityTestcase1 execute testresult = " +testresult);
		} catch (DiagnosticsException e) {
			TestLog.info("DiagnosticsException :: " + e.getMessageId());
		}
	}

	public void unInit() {
		if(testresult) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}
}
