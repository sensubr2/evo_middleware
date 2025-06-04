/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  CableScan
 *  File Name           	:  CableScan_008_IsNetworkScanInProgress.java
 *  Description				:  TestCase to check isNetworkScanInProgress without starting NetworkScan
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;

/*TestCase to check isNetworkScanInProgress without starting NetworkScan */

public class CableScan_008_IsNetworkScanInProgress extends TestCase {

	private TransportStreamManager tpStreamMgr;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("CableScan_008_IsNetworkScanInProgress init");
		
		/* Get an instance of the transport stream manager */
		tpStreamMgr = TransportStreamManager.getInstance();

		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_008_IsNetworkScanInProgress execute");

		TestLog
		.debug("checking isNetworkScanInProgress without starting Scan:");
		if (tpStreamMgr.isNetworkScanInProgress()) {
			/* If above API returns TRUE value which is 
			 * undesirable hence TC fails */
			TestLog.debug("TestCase Failed:");
			setResult(FAIL);
		} else {
			/* If it returns FALSE then TC is passed */
			TestLog.debug("TestCase Passed:");
			setResult(PASS);
		}
		TestLog.debug("Initiating Auto Scan:");
	}

	public void unInit() {

		TestLog.debug("CableScan_008_IsNetworkScanInProgress uninit:");

		/* Stop the scan operation once it is completed */
		try {
			TestLog.debug("stopHomeNetworkAutoSearch:");
			tpStreamMgr.stopHomeNetworkAutoSearch();
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStreamException:");
		}
		
		/* Deallocate the memory assigned for the object */
		tpStreamMgr = null;

	}

}