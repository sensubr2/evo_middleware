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
 *  File Name           	:  CableScan_005_ScanOnlyForFTAnCASServices.java
 *  Description				:  simple cable scan operation with NetworkSearchFilter.TS_SOURCE_APPLICATION
 *  						:  and to search only FTA and CAS services.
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
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.CableDeliveryDescriptor;
import com.nds.epg.system.transportstream.CableNetworkInformation;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.NetworkSearchFilter;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.TransportStreamException;


/* Testcase to perform cable scan operation with valid param values and sourceType 
 * NetworkSearchFilter.TS_SOURCE_APPLICATION and to search only FTA (Free To Air) and CAS services */

public class CableScan_005_ScanOnlyForFTAnCASServices extends TestCase implements
		NetworkScanStatusListener {

	private TestCaseParam tcp = null;

	CableNetworkInformation cableNWInfoObj;
	TransportStreamManager transportSMObj;
	NetworkInformation nwInfoObj = null;
	
	private long[] symrate = new long[2];
	private long[] modulation = new long[2];
	private int fecInnerRate;
	private int fecOuterRate;
	private long startFreq;
	private long endFreq;
	private long stepFreq;
	private int stepForEndFreq = 0;
	private int[] tsSources = {NetworkSearchFilter.TS_SOURCE_APPLICATION};
	private int searchMode;

	boolean status = false;
	boolean passStatus = false;

	public boolean init(String SequenceId, TestCaseParam param) {
		TestLog.debug("Entering CableScan_005_ScanOnlyForFTAnCASServices: init");
		tcp = param;
		
		/* Get TransportStreamManager instance for further use in the TC */
		transportSMObj = TransportStreamManager.getInstance();
		
		/* Get CableNetworkInformation object to set network information like frequency, modulation
		 * FEC inner and outer rate so on... */
		cableNWInfoObj = (CableNetworkInformation) transportSMObj.getNetworkInformation
						(NetworkInformation.NETWORK_INFO_TYPE_CABLE);
		
		/* Get the values from the .xml file */
		startFreq = ParameterExtractor.getIntParamValue(tcp, "startfreq");
		endFreq = ParameterExtractor.getIntParamValue(tcp, "endfreq");
		symrate[0] = ParameterExtractor.getIntParamValue(tcp, "symrate");
		modulation[0] = ParameterExtractor.getIntParamValue(tcp, "modulation");
		stepFreq = ParameterExtractor.getIntParamValue(tcp, "stepfreq");
		fecOuterRate = ParameterExtractor.getIntParamValue(tcp, "FECOuterRate");
		fecInnerRate = ParameterExtractor.getIntParamValue(tcp, "FECInnerRate");
		searchMode = ParameterExtractor.getIntParamValue(tcp, "searchMode");
		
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

		TestLog.debug("Entering CableScan_005_ScanOnlyForFTAnCASServices: execute");

		try {
			/* START: Get Delivery descriptor */
			TestLog.debug("getting TransportStreamList:");
			TransportStreamList tsList = (TransportStreamList) transportSMObj
			.getTransportStreamList();

			TransportStream tpStream;
			CableDeliveryDescriptor deliveryDiscEx;
			tpStream = (TransportStream) tsList.elementAt(0);
			byte tranportStreamType = tpStream.getTransportStreamType();
			if(tranportStreamType == TransportStream.TS_TYPE_CABLE) {
				deliveryDiscEx = (CableDeliveryDescriptor) tpStream.getDeliveryDescriptorEx();
				TestLog.debug("Frequency at Index 1" + deliveryDiscEx.getFrequency());

				TestLog.debug("getting CableDeliveryDescriptor:");
				deliveryDiscEx = (CableDeliveryDescriptor) tpStream.getDeliveryDescriptorEx();
				/* END: Get Delivery descriptor */

				/* Set network information parameters, valid ones */
				cableNWInfoObj.setStartFrequency(startFreq);
				cableNWInfoObj.setEndFrequency(endFreq);
				cableNWInfoObj.setStepFrequency(stepFreq);
				cableNWInfoObj.setSymbolRate(symrate);
				cableNWInfoObj.setModulation(modulation);
				cableNWInfoObj.setFECOuterRate(fecOuterRate);
				cableNWInfoObj.setFECInnerRate(fecInnerRate);

				/* get the instance of networkSearchFilter which will be used for setting the filter with
				 * SEARCH_MODE, SEARCH_TYPE, NETWORK_INFO and SOURCE_TYPE*/
				NetworkSearchFilter nwSearchFilterObj = NetworkSearchFilter.getOtherNetworkSearchFilter();

				/* Setting the filter parameters SEARCH_MODE, SEARCH_TYPE, NETWORK_INFO and SOURCE_TYPE */
				nwSearchFilterObj.setSearchMode(searchMode);
				nwSearchFilterObj.setSearchType(NetworkSearchFilter.SEARCH_TYPE_SINGLE_SCAN);
				nwSearchFilterObj.setNetworkType(NetworkInformation.NETWORK_INFO_TYPE_CABLE);
				nwSearchFilterObj.setSearchTSSources(tsSources);

				/* Read already set filter parameters */
				TestLog.debug("Search mode: " + nwSearchFilterObj.getSearchMode());
				TestLog.debug("Search type: " + nwSearchFilterObj.getSearchType());
				TestLog.debug("Search Search TS sources: " + nwSearchFilterObj.getSearchTSSources());

				/* Starting cable scan */			
				TransportStreamManager.getInstance().startNetworkScan(nwSearchFilterObj,
						cableNWInfoObj, true);

				/* wait for cable scan operation to complete and to receive the callback */
				stall(CableScanSuite.CABLE_SCAN_WAIT);
			} else {
				deliveryDiscEx = (CableDeliveryDescriptor) tpStream.getDeliveryDescriptorEx();
				TestLog.debug("Transport stream is not of cable network ");
				status = false;
			}
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameter");
			status = false;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
			status = false;
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStream: ");
			status = false;
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException: ");
			status = false;
		}
	}

	public void unInit() {

		TestLog.debug("Exiting CableScan_005_ScanOnlyForFTAnCASServices: unInit");
		
		TestLog.debug("deRegisterNetworkScanStatusListener:");
		/* Deregister the listeners registered */
		transportSMObj.deRegisterNetworkScanStatusListener(this);

		/* Deallocate the memory assigned for the objects */
		transportSMObj = null;
		cableNWInfoObj = null;
		
		if((status == true) && (passStatus == true))
			setResult(PASS);
		else
			setResult(FAIL);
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
			status = true;
			stall(0);
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_SERVICE:
			TestLog.debug("ScanStatus: Search found new service ");
			passStatus = true;
			break;
		default:
			TestLog.debug("ScanStatus: default Case: doesn't match any valid case ");
			break;

		}
	}
}
