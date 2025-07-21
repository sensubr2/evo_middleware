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
 *  File Name           	:  CableScan_029_ScanWithNetworkInfoTypeAsSatellite.java
 *  Description				:  Cable scan operation with NetworkInformation.NETWORK_INFO_TYPE_SATELLITE
 *  						:  in NetworkSearchFilter. 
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

/* Testcase to perform Cable scan operation with NetworkInformation.NETWORK_INFO_TYPE_SATELLITE in NetworkSearchFilter */

public class CableScan_029_ScanWithNetworkInfoTypeAsSatellite extends TestCase implements
		NetworkScanStatusListener {

	private TestCaseParam tcp = null;
	
	SystemManager teletext = null;

	CableNetworkInformation cableNWInfoObj;
	TransportStreamManager transportSMObj;
	NetworkInformation nwInfoObj = null;

	/* Local variable declarations */
	boolean stateStatus = false;
	
	private long[] symrate = new long[2];
	private long[] modulation = new long[2];
	private int fecInnerRate;
	private int fecOuterRate;
	private int startFreq;
	private int endFreq;
	private int stepFreq;
	int[] tsSources = {NetworkSearchFilter.TS_SOURCE_APPLICATION};

	public boolean init(String SequenceId, TestCaseParam param) {
		TestLog.debug("CableScan_029_ScanWithNetworkInfoTypeAsSatellite: init");
		tcp = param;
		
		/* Get TransportStreamManager instance for further use in the TC */
		transportSMObj = TransportStreamManager.getInstance();
		
		/* Get CableNetworkInformation object to set network information like frequency, modulation
		 * FEC inner and outer rate so on... */
		cableNWInfoObj = (CableNetworkInformation) transportSMObj.
						getNetworkInformation(CableNetworkInformation.NETWORK_INFO_TYPE_CABLE);

		try {
			TestLog.debug("registerNetworkScanStatusListener:");
			TransportStreamManager.getInstance()
			.registerNetworkScanStatusListener(TransportStreamManager.REGISTER_ALL_NOTICIATIONS, this);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
			setResult(FAIL);
		}
		
		/* Get the values from the .xml file */
		symrate[0] = (long)ParameterExtractor.getIntParamValue(tcp, "symrate");
		modulation[0] = (long)ParameterExtractor.getIntParamValue(tcp, "modulation");
		startFreq = ParameterExtractor.getIntParamValue(tcp, "startfreq");
		endFreq = ParameterExtractor.getIntParamValue(tcp, "endfreq");
		stepFreq = ParameterExtractor.getIntParamValue(tcp, "stepfreq");
		fecOuterRate = ParameterExtractor.getIntParamValue(tcp, "FECOuterRate");
		fecInnerRate = ParameterExtractor.getIntParamValue(tcp, "FECInnerRate");
		
		return true;
	}

	public void execute() {
		TestLog.debug("Entering CableScan_029_ScanWithNetworkInfoTypeAsSatellite: execute");

		try {
			/* Setting network information for scan operation */
			cableNWInfoObj.setStartFrequency(startFreq);
			cableNWInfoObj.setEndFrequency(endFreq);
			cableNWInfoObj.setStepFrequency(stepFreq);			
			cableNWInfoObj.setSymbolRate(symrate);
			cableNWInfoObj.setModulation(modulation);
			cableNWInfoObj.setFECOuterRate(fecOuterRate);
			cableNWInfoObj.setFECInnerRate(fecInnerRate);
			
			NetworkSearchFilter nwSearchFilterObj = NetworkSearchFilter.getOtherNetworkSearchFilter();
			
			/* Setting filter parameters for scan*/
			nwSearchFilterObj.setSearchMode(NetworkSearchFilter.SEARCH_MODE_ALL);
			nwSearchFilterObj.setSearchType(NetworkSearchFilter.SEARCH_TYPE_SINGLE_SCAN);
			nwSearchFilterObj.setNetworkType(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);
			nwSearchFilterObj.setSearchTSSources(tsSources);

			TestLog.debug("Search mode: " + nwSearchFilterObj.getSearchMode());
			TestLog.debug("Search type: " + nwSearchFilterObj.getSearchType());
			TestLog.debug("Search Search TS sources: " + nwSearchFilterObj.getSearchTSSources());

			/* Scan starts here */	
			TransportStreamManager.getInstance().startNetworkScan(nwSearchFilterObj,
					cableNWInfoObj, true);
			
			/* Wait for scan operation to be completed */
			stall(CableScanSuite.CABLE_SCAN_WAIT);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameter");
			stateStatus = false;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
			stateStatus = false;
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStream: ");
			stateStatus = false;
		}
	}

	public void unInit() {

		TestLog.debug("Exiting CableScan_029_ScanWithNetworkInfoTypeAsSatellite: unInit");
		/* Deregister the signals listeners */
		TestLog.debug("deRegisterNetworkScanStatusListener:");

		transportSMObj.deRegisterNetworkScanStatusListener(this);
		
		if(stateStatus == true)
			setResult(PASS);
		else
			setResult(FAIL);
		
		/* Deallocte the memory assigned for the objects */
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
			stateStatus = true;
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_TRANSPORT:
			TestLog.debug("ScanStatus: Search found new transport");
			
			break;
		case NetworkScanStatusListener.SEARCH_PROGRESS:
			TestLog.debug("ScanStatus: Search in progress....");
			
			break;
		case NetworkScanStatusListener.SEARCH_COMPLETED:
			TestLog.debug("ScanStatus: Search completed.");
			stateStatus = true;
			stall(0);
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_SERVICE:
			TestLog.debug("ScanStatus: Search found new service ");
			stateStatus = false;
			break;
		default:
			TestLog.debug("ScanStatus: default: no case matched");
			break;
		}
	}

}