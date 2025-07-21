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
 *  File Name           	:  CableScan_015_PerformScanTwiceWithoutStopping.java
 *  Description				:  TC to perform startNetworkScan twice without stopping.
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.CableNetworkInformation;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.NetworkSearchFilter;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.appbase.InvalidParameterException;

/*TestCase to perform startNetworkScan operation twice without stopping */

public class CableScan_015_PerformScanTwiceWithoutStopping extends TestCase implements NetworkScanStatusListener {

	private TransportStreamManager tpStreamMgr;
	private NetworkSearchFilter nwSearchFilterObj;
	private CableNetworkInformation cableNWInfoObj;

	/* Local variable declarations */
	long[] symrate = new long[2];
	long[] modulation = new long[2];
	private int fecInnerRate;
	private int fecOuterRate;
	private int startFreq;
	private int endFreq;
	private int stepFreq;
	int[] tsSources = {NetworkSearchFilter.TS_SOURCE_APPLICATION};
	
	private boolean status = true;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("CableScan_015_PerformScanTwiceWithoutStopping init");
		
		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();

		/* Get an instance of network search filter */
		nwSearchFilterObj = NetworkSearchFilter.getOtherNetworkSearchFilter();
		
		/* Get CableNetworkInformation object to set network information like frequency, modulation
		 * FEC inner and outer rate so on... */
		cableNWInfoObj = (CableNetworkInformation)tpStreamMgr.
						getNetworkInformation(NetworkInformation.NETWORK_INFO_TYPE_CABLE);
		
		/* Get the values from the .xml file */
		symrate[0] = (long)ParameterExtractor.getIntParamValue(tcp, "symrate");
		modulation[0] = (long)ParameterExtractor.getIntParamValue(tcp, "modulation");
		startFreq = ParameterExtractor.getIntParamValue(tcp, "startfreq");
		endFreq = ParameterExtractor.getIntParamValue(tcp, "endfreq");
		stepFreq = ParameterExtractor.getIntParamValue(tcp, "stepfreq");
		fecOuterRate = ParameterExtractor.getIntParamValue(tcp, "FECOuterRate");
		fecInnerRate = ParameterExtractor.getIntParamValue(tcp, "FECInnerRate");
		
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

		TestLog.debug("CableScan_015_PerformScanTwiceWithoutStopping execute");

		try {
			/* use network information object to set the frequency, modulation
			 * FEC rate, symbol rate */
			/* Set network information parameters, valid ones */
			cableNWInfoObj.setStartFrequency(startFreq);
			cableNWInfoObj.setEndFrequency(endFreq);
			cableNWInfoObj.setStepFrequency(stepFreq);			
			cableNWInfoObj.setSymbolRate(symrate);
			cableNWInfoObj.setModulation(modulation);
			cableNWInfoObj.setFECOuterRate(fecOuterRate);
			cableNWInfoObj.setFECInnerRate(fecInnerRate);
			
			/* Setting the filter parameters SEARCH_MODE, SEARCH_TYPE, NETWORK_INFO and SOURCE_TYPE */
			nwSearchFilterObj.setSearchMode(NetworkSearchFilter.SEARCH_MODE_ALL);
			nwSearchFilterObj.setSearchType(NetworkSearchFilter.SEARCH_TYPE_SINGLE_SCAN);
			nwSearchFilterObj
			.setNetworkType(NetworkInformation.NETWORK_INFO_TYPE_CABLE);
			nwSearchFilterObj.setSearchTSSources(tsSources);

			/* Starting the scan operation */
			TestLog.debug("Initiating Auto Scan:");
			tpStreamMgr.startNetworkScan(nwSearchFilterObj,
					cableNWInfoObj, true);

			TestLog.debug("Initiating Auto Scan again:");
			tpStreamMgr.startNetworkScan(nwSearchFilterObj,
					cableNWInfoObj, true);
			stall(CableScanSuite.CABLE_SCAN_WAIT);
			TestLog.debug("did not throw any Exception So TestCase Failed:");
			status = false;

		} catch (IllegalArgumentException e) {
			TestLog.debug("got IllegalArgumentException:");
			status = false;
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStreamException So TestCase Passed:");
			status = true;
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameter");
			status = false;
		}
		
	}

	public void notifyNetworkScanStatus(NetworkScanStatusEvent scanStatus) {
		TestLog.debug("notifyNetworkScanStatus : status = "
				+ scanStatus.getScanStatus() + " : network_type = "
				+ scanStatus.getNetworkType());
		switch (scanStatus.getScanStatus()) {
		case NetworkScanStatusListener.SEARCH_STARTED:
			TestLog.debug("ScanStatus: Search started...");
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_TRANSPORT:
			TestLog.debug("ScanStatus: Search found new transport");
			
			break;
		case NetworkScanStatusListener.SEARCH_PROGRESS:
			TestLog.debug("ScanStatus: Search in progress....");
			
			break;
		case NetworkScanStatusListener.SEARCH_COMPLETED:
			TestLog.debug("ScanStatus: Search completed.");
			
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_SERVICE:
			TestLog.debug("ScanStatus: Search found new service ");
			break;
		default:
			TestLog.debug("ScanStatus: default Case: doesn't match any valid case ");
			break;
		}
	}

	public void unInit() {

		TestLog.debug("CableScan_015_PerformScanTwiceWithoutStopping uninit:");
	
		/* Derigister the scan status listener */
		TestLog.debug("deRegisterNetworkScanStatusListener:");
		tpStreamMgr.deRegisterNetworkScanStatusListener(this);

		/* Deallocate the memory assigned for the objects */
		tpStreamMgr = null;
		nwSearchFilterObj = null;
		
		/* Set the status of the TestCase */
		if(status == true)
			setResult(PASS);
		else
			setResult(FAIL);
	}
}
