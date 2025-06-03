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
 *  File Name           	:  CableScan_001_ScanWithDifferentSourceTypes.java
 *  Description				:  simple cable scan operation with 
 *  						:  different sourceTypes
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
import com.nds.epg.system.transportstream.CableNetworkInformation;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.NetworkSearchFilter;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.TransportStreamException;


/* Test case to perform cable scan operation with valid param values and  
 * and different sourceTypes */

public class CableScan_001_ScanWithDifferentSourceTypes extends TestCase implements
		NetworkScanStatusListener {

	private TestCaseParam tcp = null;

	private CableNetworkInformation cableNWInfoObj;
	TransportStreamManager transportSMObj;
	NetworkInformation nwInfoObj = null;
	int[] tsSources = new int[1] ;

	boolean status = false;

	public boolean init(String SequenceId, TestCaseParam param) {
		TestLog.debug("Entering CableScan_001_ScanWithDifferentSourceTypes: init");
		tcp = param;
		
		/* Get TransportStreamManager instance for further use in the TC */
		transportSMObj = TransportStreamManager.getInstance();
		
		/* Get CableNetworkInformation object to set network information like frequency, modulation
		 * FEC inner and outer rate so on... */
		cableNWInfoObj = (CableNetworkInformation) transportSMObj.
						getNetworkInformation(NetworkInformation.NETWORK_INFO_TYPE_CABLE);
		
		try {
			/* Register NetworkScanStatusListener for receiving ALL_NOTICIATIONS */ 
			TransportStreamManager.getInstance()
			.registerNetworkScanStatusListener(TransportStreamManager.REGISTER_ALL_NOTICIATIONS, this);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
			setResult(FAIL);
		}
		return true;
	}

	public void execute() {
		/* Here tsSource is NetworkSearchFilter.TS_SOURCE_HOME_TS */
		tsSources[0] = ParameterExtractor.getIntParamValue(tcp, "tsSource");
		
		TestLog.debug("Entering CableScan_001_ScanWithDifferentSourceTypes: execute");

		try {
		
			/* get an instance of networkSearchFilter which will be used for setting the filter with
			 * SEARCH_MODE, SEARCH_TYPE, NETWORK_INFO and SOURCE_TYPE*/
			NetworkSearchFilter nwSearchFilterObj = NetworkSearchFilter
			.getOtherNetworkSearchFilter();

			/* Setting the filter parameters SEARCH_MODE, SEARCH_TYPE, NETWORK_INFO and SOURCE_TYPE */
			nwSearchFilterObj.setSearchMode(NetworkSearchFilter.SEARCH_MODE_ALL);
			nwSearchFilterObj.setSearchType(NetworkSearchFilter.SEARCH_TYPE_SINGLE_SCAN);
			nwSearchFilterObj
			.setNetworkType(NetworkInformation.NETWORK_INFO_TYPE_CABLE);
			nwSearchFilterObj.setSearchTSSources(tsSources);

			/* Read already set filter parameters */
			TestLog.debug("Search mode: " + nwSearchFilterObj.getSearchMode());
			TestLog.debug("Search type: " + nwSearchFilterObj.getSearchType());
			TestLog.debug("Search Search TS sources: " + nwSearchFilterObj.getSearchTSSources());

			/* Starting cable scan */			
			TransportStreamManager.getInstance().startNetworkScan(nwSearchFilterObj,
					cableNWInfoObj, false);
			
			/* wait for cable scan operation to complete and to receive the callback */
			stall(CableScanSuite.CABLE_SCAN_WAIT);
			
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameter");
			status = false;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
			status = false;
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStream: ");
			status = false;
		}
	}

	public void unInit() {

		TestLog.debug("Exiting CableScan_001_ScanWithDifferentSourceTypes: unInit");
		/* Deregister the listeners */
		transportSMObj.deRegisterNetworkScanStatusListener(this);
		
		if(status == true)
			setResult(PASS);
		else
			setResult(FAIL);
		
		/* Free the memory assigned for the objects */
		/* set initialized objects with null */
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
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_TRANSPORT:
			TestLog.debug("ScanStatus: Search found new transport");
			
			break;
		case NetworkScanStatusListener.SEARCH_PROGRESS:
			TestLog.debug("ScanStatus: Search in progress....");
			
			break;
		case NetworkScanStatusListener.SEARCH_COMPLETED:
			TestLog.debug("ScanStatus: Search completed.");
			/* Only when this notification is received, TC is passed */
			status = true;
			stall(0);
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_SERVICE:
			TestLog.debug("ScanStatus: Search found new service ");
			break;
		default:
			TestLog.debug("ScanStatus: Default case");
			break;
		}
	}
}
