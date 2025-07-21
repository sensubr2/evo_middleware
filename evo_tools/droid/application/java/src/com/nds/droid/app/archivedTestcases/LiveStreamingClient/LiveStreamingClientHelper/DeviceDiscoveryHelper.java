/*****************************************************************************
 *  Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  LiveStreaming
 *  File Name               :  DeviceDiscoveryHelper.java
 *  Author                  :  Asif Kamal
 *	Date					:  07/14/2014
 *****************************************************************************
 */

package com.nds.droid.app.testcases.LiveStreamingClient.LiveStreamingClientHelper;

import com.nds.core.dlna.DLNADeviceDiscoveryFilter;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceList;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceDiscoveryStatus;
import com.nds.core.dlna.DeviceDiscoveryStatusListener;
import com.nds.droid.framework.util.TestLog;

public class DeviceDiscoveryHelper  implements DeviceDiscoveryStatusListener {
	
	private DLNADeviceHandler dlnaDeviceHandler;
	private DLNADeviceList dlnaDeviceList = null;
	private boolean isResultsReady;
	
	private static DeviceDiscoveryHelper _instance = null;
	
	public static DeviceDiscoveryHelper getInstance() {
		if(_instance == null) {
			_instance = new DeviceDiscoveryHelper();
		}
		return _instance;
	}
	
	
	
	public void startDeviceDiscovery(DLNADeviceHandler handler) {
		
		TestLog.info("[DeviceDiscoveryHelper][startDeviceDiscovery()] Inside startDeviceDiscovery()");
		
		if( handler != null){
			
			handler.addDeviceDiscoveryStatusListener(this);
			
			try {
				
				handler.startDeviceDiscovery();
				
			} catch (DLNAException e) {
				TestLog.info("[DeviceDiscoveryHelper][startDeviceDiscovery()] DLNAException : "+ e.getExceptionId());
			}
			
		}
		
		TestLog.info("[DeviceDiscoveryHelper][startDeviceDiscovery()] Exit from startDeviceDiscovery()");

	}

	public DLNADeviceHandler getDeviceHandler(){
		TestLog.info("[DeviceDiscoveryHelper][getDeviceHandler()] Inside getDeviceHandler()");
		DLNADeviceHandler deviceHandler = null;
		
		DLNAManager dlnaManger = DLNAManager.getInstance();
		
		DLNADeviceDiscoveryFilter deviceDiscoveryFilter = new DLNADeviceDiscoveryFilter();
		deviceDiscoveryFilter.setDeviceType(DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_TYPE_DMS);
		deviceDiscoveryFilter.setFilterType(DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_FILTER_MEDIAGATEWAY);
		
		deviceHandler = dlnaManger.createDLNADeviceHandler(deviceDiscoveryFilter);
		
		TestLog.info("[DeviceDiscoveryHelper][getDeviceHandler()] Exit from getDeviceHandler()");
		
		dlnaDeviceHandler = deviceHandler;
		
		return deviceHandler;
	}
	
	public void destoyDeviceDiscovery(DLNADeviceHandler dlnaDeviceHandler){
		
		if(dlnaDeviceHandler != null){
			try {
				dlnaDeviceHandler.stopDeviceDiscovery();
			} catch (DLNAException e) {
				System.out.println("[DeviceDiscoveryHelper][destoyDeviceDiscovery()] DLNAException : "+e.getExceptionId());
			}
		}
	}
	
	public DLNADeviceList getDeviceList(){		
		return dlnaDeviceList;	
	}
	
	public boolean isResultsReady(){
		return isResultsReady;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.dlna.DLNADeviceUpdateListener#deviceDiscoveryStatusReceived(com.nds
	 * .core.dlna.DeviceDiscoveryStatus)
	 */

	public void deviceDiscoveryStatusReceived(DeviceDiscoveryStatus deviceDiscoveryStatus) {
		
		TestLog.info(" [DeviceDiscoveryHelper][deviceDiscoveryStatusReceived()] Status: "+ deviceDiscoveryStatus.getDiscoveryStatus());
		
		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED) {
				
			try {
				dlnaDeviceList = dlnaDeviceHandler.getDeviceList();
				TestLog.info("[DeviceDiscoveryHelper][deviceDiscoveryStatusReceived()] DLNA Device list is  " + dlnaDeviceList.size());
				if (dlnaDeviceList != null && dlnaDeviceList.size() > 0) {
					isResultsReady = true;
				}
			} catch (DLNAException e) {
				TestLog.info("[DeviceDiscoveryHelper][deviceDiscoveryStatusReceived()] DLNAException while getting device dlist  " +e.getExceptionId());
			}
		}

	}
}
