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
 *  File Name           	:  CableScan_009_RegisterToReceiveOnlySearchCompleteScanNotification.java
 *  Description				:  Simple cable scan but register network scan 
 *  						   status listener with search complete notification only
 *  						   and check whether other notifications are also received
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.transportstream.CableNetworkInformation;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.NetworkSearchFilter;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.TransportStreamException;


/* Simple cable scan but register network scan status listener with search complete notification only 
 * and check whether other notifications are received */

public class CableScan_009_RegisterToReceiveOnlySearchCompleteScanNotification extends TestCase implements
		NetworkScanStatusListener {

	private TestCaseParam tcp = null;
	SystemManager teletext = null;

	CableNetworkInformation cableNWInfoObj;
	TransportStreamManager transportSMObj;
	NetworkInformation nwInfoObj = null;
	
	/* Local declarations */
	private long[] symrate = new long[2];
	private long[] modulation = new long[2];
	private int fecInnerRate;
	private int fecOuterRate;
	private int startFreq;
	private int endFreq;
	private int stepFreq;
	private int[] tsSources = {NetworkSearchFilter.TS_SOURCE_APPLICATION};
	
	boolean passStatus = false;
	boolean failStatus = false;

	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.debug("Entering CableScan_009_RegisterToReceiveOnlySearchCompleteScanNotification: init");
		tcp = param;
		
		/* Get TransportStreamManager instance for further use in the TC */
		transportSMObj = TransportStreamManager.getInstance();
		
		/* Get CableNetworkInformation object to set network information like frequency, modulation
		 * FEC inner and outer rate so on... */
		cableNWInfoObj = (CableNetworkInformation) transportSMObj.
						getNetworkInformation(NetworkInformation.NETWORK_INFO_TYPE_CABLE);

		/* Get the values from the .xml file */
		symrate[0] = ParameterExtractor.getIntParamValue(tcp, "symrate");
		modulation[0] = ParameterExtractor.getIntParamValue(tcp, "modulation");
		startFreq = ParameterExtractor.getIntParamValue(tcp, "startfreq");
		endFreq = ParameterExtractor.getIntParamValue(tcp, "endfreq");
		stepFreq = ParameterExtractor.getIntParamValue(tcp, "stepfreq");
		fecOuterRate = ParameterExtractor.getIntParamValue(tcp, "FECOuterRate");
		fecInnerRate = ParameterExtractor.getIntParamValue(tcp, "FECInnerRate");

		try {
			TestLog.debug("registerNetworkScanStatusListener:");
			TransportStreamManager.getInstance()
			.registerNetworkScanStatusListener(NetworkScanStatusListener.SEARCH_COMPLETED, this);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
			setResult(FAIL);
		}
		return true;
	}

	public void execute() {

		TestLog.debug("Entering CableScan_009_RegisterToReceiveOnlySearchCompleteScanNotification: execute");

		try {
			/* Set network information parameters, valid ones */
			cableNWInfoObj.setStartFrequency(startFreq);
			cableNWInfoObj.setEndFrequency(endFreq);
			cableNWInfoObj.setStepFrequency(stepFreq);			
			cableNWInfoObj.setSymbolRate(symrate);
			cableNWInfoObj.setModulation(modulation);
			cableNWInfoObj.setFECOuterRate(fecOuterRate);
			cableNWInfoObj.setFECInnerRate(fecInnerRate);

			NetworkSearchFilter nwSearchFilterObj = NetworkSearchFilter
			.getOtherNetworkSearchFilter();

			nwSearchFilterObj.setSearchMode(NetworkSearchFilter.SEARCH_MODE_ALL);
			nwSearchFilterObj.setSearchType(NetworkSearchFilter.SEARCH_TYPE_SINGLE_SCAN);
			nwSearchFilterObj
			.setNetworkType(NetworkInformation.NETWORK_INFO_TYPE_CABLE);
			nwSearchFilterObj.setSearchTSSources(tsSources);


			/* Starting scan operation */		
			TransportStreamManager.getInstance().startNetworkScan(nwSearchFilterObj,
					cableNWInfoObj, true);

			/* Wait for the operation to be completed */
			stall(CableScanSuite.CABLE_SCAN_WAIT);
			
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameter");
			passStatus = false;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
			passStatus = false;
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStream: ");
			passStatus = false;
		}
	}

	public void unInit() {

		TestLog.debug("Exiting CableScan_009_RegisterToReceiveOnlySearchCompleteScanNotification: unInit");
		
		if((passStatus == true) && (failStatus == true)) {
			setResult(FAIL);
		} else if((passStatus == true) && (failStatus == false)) {
			setResult(PASS);
		}
		/* De register the signals listeners */
		TestLog.debug("deRegisterNetworkScanStatusListener:");
		transportSMObj.deRegisterNetworkScanStatusListener(this);
		
		/* Deallocate the memory assigned for the objects */
		transportSMObj = null;
		cableNWInfoObj = null;
	}

	public void notifyNetworkScanStatus(NetworkScanStatusEvent scaninfo) {
		TestLog.debug("notifyNetworkScanStatus : status = "
				+ scaninfo.getScanStatus() + " : network_type = "
				+ scaninfo.getNetworkType());
		switch (scaninfo.getScanStatus()) {
		case NetworkScanStatusListener.SEARCH_STARTED:
			TestLog.debug("ScanStatus: Search started...");
			failStatus = true;
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_TRANSPORT:
			TestLog.debug("ScanStatus: Search found new transport");
			failStatus = true;
			break;
		case NetworkScanStatusListener.SEARCH_PROGRESS:
			TestLog.debug("ScanStatus: Search in progress....");
			failStatus = true;
			break;
		case NetworkScanStatusListener.SEARCH_COMPLETED:
			TestLog.debug("ScanStatus: Search completed.");
			stall(0);
			passStatus = true;
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_SERVICE:
			TestLog.debug("ScanStatus: Search found new service ");
			failStatus = true;
			break;
		default:
			TestLog.debug("ScanStatus: default Case: doesn't match any valid case ");
			break;
		}
	}
}