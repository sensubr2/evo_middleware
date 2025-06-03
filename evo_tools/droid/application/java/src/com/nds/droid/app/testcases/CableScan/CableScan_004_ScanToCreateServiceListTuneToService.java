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
 *  File Name           	:  CableScan_004_ScanToCreateServiceListTuneToService.java
 *  Description				:  TC to perform startNetworkScan operation and tune to service
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.core.ObjectNotCreatedException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.CableNetworkInformation;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.NetworkSearchFilter;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.system.transportstream.NetworkConfig;

/* TestCase to perform startNetworkScan operation, once we get searchComplete notification
 * create the service list */

public class CableScan_004_ScanToCreateServiceListTuneToService extends TestCase implements NetworkScanStatusListener,
		StreamStateListener {

	private TransportStreamManager tpStreamMgr;
	private NetworkSearchFilter nwSearchFilterObj;
	private CableNetworkInformation cableNWInfoObj;
	NetworkConfig netConfig = null;
	
	/* Local variable declarations */
	private int[] tsSources = {NetworkSearchFilter.TS_SOURCE_HOME_TS};
	
	/* Test case status */
	boolean status = false;
	
	public boolean init(String SequenceId, TestCaseParam tcp) {
		TestLog.debug("CableScan_004_ScanToCreateServiceListTuneToService inside init");
		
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
		TestLog.debug("CableScan_004_ScanToCreateServiceListTuneToService inside execute");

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
			
			/* Once search completed, start creating the service list for 
			 * the services found in the search */
			
			EPGServiceList scanServiceList = null;
			TestLog.debug("serviceSelector = new ServiceSelector()");
			
			/* get the composite service filter to set the filter parameters */
			CompositeServiceFilter cf = CompositeServiceFilter
					.getCompositeServiceFilter();
			EPGServiceListFilter sf = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			try {
				sf.setDVBServiceTypeMask(DVBServiceFilter.SVC_TYPE_ALL_MASK);
				sf.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
				sf.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
				sf.setOtherNetworkServiceListSource(EPGServiceListFilter.
						OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH);
				cf.add(sf);
				scanServiceList = ServiceListFactory.getInstance()
						.getEPGServiceList(cf);
			} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException: getScanServiceList");
					status = false;
			} catch (ObjectNotCreatedException e) {
					TestLog.debug("ObjectNotCreatedException: getScanServiceList");
					status = false;
			}
			TestLog.debug("Number of valid services in the list : " + scanServiceList.numberOfValidServices());

			/* Tuning to a service: starts here */
			if(scanServiceList != null) {
				TransportStreamList list = null;
				DVBService service = (DVBService)scanServiceList.get(1);
				ServiceLocator serviceLocator = service.getServiceLocator();
				try {
					TestLog.debug("Tuning to serviceLocator- " +serviceLocator.getType());
					StreamManager.getInstance().tune(serviceLocator, true);
				} catch (InvalidLocatorException e1) {
					TestLog.debug("InvalidLocatorException :");
					status = false;
				} catch (StreamException e1) {
					TestLog.debug("StreamException :");
					status = false;
				}
				try {
					/* Get the list of transport streams */
					list = TransportStreamManager.getInstance().getTransportStreamList();
				} catch (PersistentStoreException e) {
					TestLog.debug("PersistentStoreException :");
				}
				if ((list != null) && (list.size() > 0)) {
					/* Get the transport stream at index 0 */
					TransportStream ts = (TransportStream) list.elementAt(0);
					try {
						/* Tuning to the transport stream which is at index 0*/
						TestLog.debug("Tuning to the transport stream....");
						TransportStreamManager.getInstance().selectTransportStream((byte) 0, ts);
						
					} catch (InvalidParameterException e) {
						TestLog.debug("InvalidParameterException :");
						status = false;
					} catch (TransportStreamException e) {
						TestLog.debug("TransportStreamException :");
						status = false;
					} catch (IllegalArgumentException e) {
						TestLog.debug("IllegalArgumentException :");
						status = false;
					} 
				}
				/* Tuning to service ends here */
				
				/* ServiceList creation if successful and is not empty then TC passes */
				status = true;
			}
			else {
				/* If service list is empty and creation of service list was 
				 * not successful TC fails */
				status = false;
			}
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_SERVICE:
			TestLog.debug("ScanStatus: Search found new service ");
			break;
		default:
			TestLog.debug("ScanStatus: Default:");
			break;
		}
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.debug("Inside streamStateChanged, streamType:" + streamType
				+ " newstate:" + newState);

		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.LIVE)) {
			TestLog.debug("TestCase Passed:");
			status = true;
		} else {
			TestLog.debug("TestCase Failed:");
			status = false;
		}
	}
	
	public void unInit() {

		TestLog.debug("CableScan_004_ScanCreateServiceListTuneToService inside uninit:");
		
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
