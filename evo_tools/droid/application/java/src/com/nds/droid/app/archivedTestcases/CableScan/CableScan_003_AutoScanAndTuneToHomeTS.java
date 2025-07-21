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
 *  File Name           	:  CableScan_008_AutoScanAndTuneToHomeTS.java
 *  Description				:  TC to perform AutoScan operation, get HOME_TS 
 *  							tune to it and check for signal Lock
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
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TunerStatus;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.TransportStream;

/* TestCase to perform AutoScan operation, once we get HOME_TS tune to it and check for signal Lock */

public class CableScan_003_AutoScanAndTuneToHomeTS extends TestCase implements NetworkScanStatusListener,
		SignalLockStatusListener {

	private TransportStreamManager tpStreamMgr;
	private TransportStream tpStream;
	
	/* Testcase status */
	boolean status = false;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("CableScan_003_AutoScanAndTuneToHomeTS inside init");
		
		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();
		
		try {
			/* registerSignalListener for lock status*/
			TestLog.debug("registerSignalListener:");
			tpStreamMgr.registerSignalListener(TransportStreamManager.TUNER_1,
					this);

			/* Register NetworkScanStatusListener for receiving ALL_NOTICIATIONS */ 
			TestLog.debug("registerNetworkScanStatusListener:");
			tpStreamMgr.registerNetworkScanStatusListener(
					TransportStreamManager.REGISTER_ALL_NOTICIATIONS, this);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameter");
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
			setResult(FAIL);
		}
		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_003_AutoScanAndTuneToHomeTS inside execute");

		try {
			/* initiating Auto scan here */
			TestLog.debug("Initiating Auto Scan:");
			tpStreamMgr.startHomeNetworkAutoSearch(0);
			
			/* Wait for the scan operation to be completed */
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

		TestLog.debug("got notifyNetworkScanStatus, status : "
				+ scanStatus.getScanStatus() + " and network_type : "
				+ scanStatus.getNetworkType());

		switch (scanStatus.getScanStatus()) {

		case NetworkScanStatusListener.SEARCH_FOUND_NEW_TRANSPORT:
			TestLog.debug("got SEARCH_FOUND_NEW_TRANSPORT:");
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_HOME_TS:
			TestLog.debug("got SEARCH_FOUND_HOME_TS:");

			try {
				tpStreamMgr.stopHomeNetworkAutoSearch();
			} catch (TransportStreamException e1) {
				TestLog.debug("ERR: TransportStreamException");
			}
			break;
		case NetworkScanStatusListener.SEARCH_COMPLETED:
			/* Once search completed notification is received 
			 * tune to the HOME_TS and check for the signal lock */
			TestLog.debug("got SEARCH_COMPLETED notification:");
			try {
				TestLog.debug("Tune To Transport Stream");
				tpStream = (TransportStream) tpStreamMgr
						.getDefaultTransportStream(TransportStreamManager.TUNER_1);
				tpStreamMgr.selectTransportStream(
						TransportStreamManager.TUNER_1, tpStream);
				stall(6000);
			} catch (InvalidParameterException e) {
				TestLog.debug("ERR: Invalid Parameter : ");
			} catch (TransportStreamException e) {
				TestLog.debug("ERR: TransportStreamException : ");
			} catch (PersistentStoreException e) {
				TestLog.debug("ERR: TransportStreamException : ");
			}
			break;
		default:
			TestLog.debug("ScanStatus: Default case");
			break;
		}
	}

	public void signalLockStatus(int tunerID, int lockStatus) {

		TestLog.debug("Got Signal Lock Status call back for the Tuner ID: "
				+ tunerID);

		if (lockStatus == TunerStatus.LOCKED) {
			/* If signal is locked TC is passed */
			TestLog.debug("Signal is Locked");
			status = true;
		} else {
			TestLog.debug("Signal is Not locked");
			status = false;
		}
	}

	public void unInit() {

		/* Deregister the listeners */
		try {
			tpStreamMgr.deRegisterSignalListener(
					TransportStreamManager.TUNER_1, this);
			tpStreamMgr.deRegisterNetworkScanStatusListener(this);
		} catch (InvalidParameterException e) {
			TestLog.debug("ERR: InvalidParameterException :");
		}

		/* Free the memory assigned for the objects */
		tpStreamMgr = null;
		tpStream = null;
		
		if(status == true)
			setResult(PASS);
		else
			setResult(FAIL);

	}

}