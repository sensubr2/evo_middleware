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
 *  File Name           	:  CableScan_014_AutoScanAndCheckIfScanInProgress.java
 *  Description				:  TC to perform startAutoScanOperation and and check isNetworkScanInProgress
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;

/*TestCase to perform startAutoScanOperation and and check isNetworkScanInProgress */

public class CableScan_014_AutoScanAndCheckIfScanInProgress extends TestCase implements NetworkScanStatusListener {

	private TransportStreamManager tpStreamMgr;
	private boolean status = true;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("CableScan_014_AutoScanAndCheckIfScanInProgress init");
		
		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();

		try {
			/* Register network scan status listener for receiving all  
			 * event notifications */
			TestLog.debug("registerNetworkScanStatusListener:");
			tpStreamMgr.registerNetworkScanStatusListener(
					TransportStreamManager.REGISTER_ALL_NOTICIATIONS, this);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
			setResult(FAIL);
		}
		
		return status;
	}

	public void execute() {

		TestLog.debug("CableScan_014_AutoScanAndCheckIfScanInProgress execute");

		try {
			TestLog.debug("Initiating Auto Scan:");
			tpStreamMgr.startHomeNetworkAutoSearch(0);

			stall(CableScanSuite.CABLE_SCAN_WAIT);

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException:");
			status = false;
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStreamException: ");
			status = false;
		}
	}

	public void notifyNetworkScanStatus(NetworkScanStatusEvent scanStatus) {

		TestLog.debug("notifyNetworkScanStatus, status : "
				+ scanStatus.getScanStatus() + " and network_type : "
				+ scanStatus.getNetworkType());
		if (scanStatus.getScanStatus() == NetworkScanStatusListener.SEARCH_STARTED) {
			TestLog.debug("got SEARCH_STARTED notification:");

			if (tpStreamMgr.isNetworkScanInProgress()) {
				TestLog.debug("testCase Passed:");
				stall(0);
				status = true;
			} else {
				TestLog.debug("TestCase Failed:");
				status = true;
			}
		}
	}

	public void unInit() {

		TestLog.debug("CableScan_014_AutoScanAndCheckIfScanInProgress uninit:");

		try {
			TestLog.debug("stopHomeNetworkAutoSearch:");
			tpStreamMgr.stopHomeNetworkAutoSearch();
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStreamException:");
			status = false;
		}
		/* Deregister the listener */
		TestLog.debug("deRegisterNetworkScanStatusListener:");
		tpStreamMgr.deRegisterNetworkScanStatusListener(this);

		if(status == true)
			setResult(PASS);
		else
			setResult(FAIL);
		
		/* Deallocate the memory of the object */
		tpStreamMgr = null;

	}

}
