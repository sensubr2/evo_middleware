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
 *  File Name           	:  CableScan_017_GetOtherNWServices.java
 *  Description				:  TC to perform startNetworkScan operation and tune to service
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.CableNetworkInformation;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.NetworkSearchFilter;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.si.service.ServiceList;

/* TestCase to perform startNetworkScan operation, once we get searchComplete notification
 * create the service list for the services found in other network, */

public class CableScan_017_GetOtherNWServices extends TestCase implements NetworkScanStatusListener {

	private TransportStreamManager tpStreamMgr;
	private NetworkSearchFilter nwSearchFilterObj;
	private CableNetworkInformation cableNWInfoObj;
	NetworkConfig netConfig = null;
	
	/* Local variable declarations */
	private int[] tsSources = {NetworkSearchFilter.TS_SOURCE_HOME_TS};
	
	/* Testcase status */
	boolean status = false;
	
	public boolean init(String SequenceId, TestCaseParam tcp) {
		TestLog.debug("CableScan_017_GetOtherNWServices inside init***");
		
		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();
		/* Get CableNetworkInformation object to set network information like frequency, modulation
		 * FEC inner and outer rate so on... */
		cableNWInfoObj = (CableNetworkInformation) tpStreamMgr.getNetworkInformation(
						NetworkInformation.NETWORK_INFO_TYPE_CABLE);

		try {
			/* Register NetworkScanStatusListener for receiving ALL_NOTICIATIONS */
			TestLog.debug("registerNetworkScanStatusListener:");
			TransportStreamManager.getInstance().registerNetworkScanStatusListener(
					TransportStreamManager.REGISTER_ALL_NOTICIATIONS, this);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
			setResult(FAIL);
		}
		
		return true;
	}

	public void execute() {
		TestLog.debug("CableScan_017_GetOtherNWServices inside execute");

		try {			
			nwSearchFilterObj = NetworkSearchFilter.getOtherNetworkSearchFilter();
			
			nwSearchFilterObj.setSearchMode(NetworkSearchFilter.SEARCH_MODE_ALL);
			nwSearchFilterObj.setSearchType(NetworkSearchFilter.SEARCH_TYPE_SINGLE_SCAN);
			nwSearchFilterObj.setNetworkType(NetworkInformation.NETWORK_INFO_TYPE_CABLE);
			nwSearchFilterObj.setSearchTSSources(tsSources);
			
			TestLog.debug("Initiating network Scan:");
			TransportStreamManager.getInstance().startNetworkScan(nwSearchFilterObj,
					cableNWInfoObj, true);

			stall(CableScanSuite.CABLE_SCAN_WAIT);

		} catch (IllegalArgumentException e) {
			TestLog.debug("got IllegalArgumentException:");
			status = false;
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStreamException: ");
			status = false;
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameter");
			status = false;
		}
	}

	public void notifyNetworkScanStatus(NetworkScanStatusEvent scanStatus) {

		TestLog.debug("notifyNetworkScanStatus, status : "
				+ scanStatus.getScanStatus() + " and network_type : "
				+ scanStatus.getNetworkType());
		ServiceList servList = null;
		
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

			/* Start: Get other network services found in the scan */
			DVBServiceFilter dvbServiceFilter;
			dvbServiceFilter = (DVBServiceFilter)DVBServiceFilter.getDVBServiceFilter();
			try {
				dvbServiceFilter.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
				TestLog.debug("getNetworkType -"+ dvbServiceFilter.getNetworkType());
				dvbServiceFilter.setDVBServiceTypeMask(EnhancedServiceFilter.SVC_TYPE_DIGITAL_RADIO_MASK);
				TestLog.debug("getDVBServiceTypeMask -"+ dvbServiceFilter.getDVBServiceTypeMask());
				dvbServiceFilter.setOtherNetworkServiceListSource(EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH);
			} catch (InvalidParameterException e1) {
				TestLog.debug("InvalidParameterException: setNetwrokType");
				status = false;
			}
			try {
				servList = tpStreamMgr.getOtherNetworkServicesSearchList(dvbServiceFilter);
			} catch(TransportStreamException e) {
				TestLog.debug("TransportStreamException: getOtherNetworkServicesSearchList");
				status = false;
			} catch(InvalidServiceFilterException e) {
				TestLog.debug("InvalidServiceFilterException: getOtherNetworkServicesSearchList");
				status = false;
			}
			if(servList != null) {
				status = true;
				TestLog.debug("OtherNetwrokServicesSearchList - " +servList.size());
			}
			/* End: Get other network services found in the scan */
			stall(0);
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_SERVICE:
			TestLog.debug("ScanStatus: Search found new service ");
			break;
		default:
			TestLog.debug("ScanStatus: Default:");
			break;
		}
	}
	
	public void unInit() {

		TestLog.debug("CableScan_017_GetOtherNWServices inside uninit:");
		
		TestLog.debug("deRegisterNetworkScanStatusListener:");
		/* Deregister the listeners registered */
		tpStreamMgr.deRegisterNetworkScanStatusListener(this);

		if(status == true)
			setResult(PASS);
		else
			setResult(FAIL);

		/* Deallocate the memory assigned for the objects */
		tpStreamMgr = null;
		nwSearchFilterObj = null;
	}

}
