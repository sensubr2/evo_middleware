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
 *  File Name           	:  CableScan_006_ScanWithAllSourceTypesAndForAllServices.java
 *  Description				:  simple cable scan operation with all sourceTypes and for all services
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


/* Testcase to perform cable scan operation with valid param values and with 
 * all combination of sourceTypes and to search for all services */

public class CableScan_006_ScanWithAllSourceTypesAndForAllServices extends TestCase implements
		NetworkScanStatusListener {

	private TestCaseParam tcp = null;

	CableNetworkInformation cableNWInfoObj;
	TransportStreamManager transportSMObj;
	NetworkInformation nwInfoObj = null;

	/* Local variable declarations */
	long[] symrate = new long[2];
	long[] modulation = new long[2];
	private int fecInnerRate;
	private int fecOuterRate;
	private long startFreq;
	private long endFreq;
	private long stepFreq;
	private int stepForEndFreq = 0;
	int[] tsSources = new int[6];
	
	boolean status = false;

	public boolean init(String SequenceId, TestCaseParam param) {
		TestLog.debug("Entering CableScan_006_ScanWithAllSourceTypesAndForAllServices: init");
		tcp = param;
		
		/* Get TransportStreamManager instance for further use in the TC */
		transportSMObj = TransportStreamManager.getInstance();
		
		/* Get CableNetworkInformation object to set network information like frequency, modulation
		 * FEC inner and outer rate so on... */
		cableNWInfoObj = (CableNetworkInformation) transportSMObj.
						getNetworkInformation(NetworkInformation.NETWORK_INFO_TYPE_CABLE);
		
		/* Get the values from the .xml file */
		fecInnerRate = ParameterExtractor.getIntParamValue(tcp, "FECInnerRate");
		fecOuterRate = ParameterExtractor.getIntParamValue(tcp, "FECOuterRate");
		stepFreq = ParameterExtractor.getIntParamValue(tcp, "stepfreq");
		stepForEndFreq = ParameterExtractor.getIntParamValue(tcp, "stepForEndFreq");
		tsSources[0] = ParameterExtractor.getIntParamValue(tcp, "tsSource[0]");
		tsSources[1] = ParameterExtractor.getIntParamValue(tcp, "tsSource[1]");
		tsSources[2] = ParameterExtractor.getIntParamValue(tcp, "tsSource[2]");
		tsSources[3] = ParameterExtractor.getIntParamValue(tcp, "tsSource[3]");
		tsSources[4] = ParameterExtractor.getIntParamValue(tcp, "tsSource[4]");
		tsSources[5] = ParameterExtractor.getIntParamValue(tcp, "tsSource[5]");
		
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
		
		TestLog.debug("Entering CableScan_006_ScanWithAllSourceTypesAndForAllServices: execute");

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

				TestLog.debug("getting CableDeliveryDescriptor:");
				deliveryDiscEx = (CableDeliveryDescriptor) tpStream
				.getDeliveryDescriptorEx();
				/* END: Get Delivery descriptor */

				/* START: get cable network information from delivery desc*/
				startFreq = deliveryDiscEx.getFrequency();
				endFreq = deliveryDiscEx.getFrequency() + stepForEndFreq;
				symrate[0] = deliveryDiscEx.getSymbolRate();
				modulation[0] = deliveryDiscEx.getModulationType();
				/* END: get cable network information from delivery desc*/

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

		TestLog.debug("Exiting CableScan_006_ScanWithAllSourceTypesAndForAllServices: unInit");
		/* Deregister the signals listeners */
		TestLog.debug("deRegisterNetworkScanStatusListener:");
		transportSMObj.deRegisterNetworkScanStatusListener(this);
		
		if(status == true)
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
			break;
		default:
			TestLog.debug("ScanStatus: default Case: doesn't match any valid case ");
			break;
		}
	}
}
