/*******************************************************************************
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
 *  File Name               :  LiveStreamingClientSuite.java
 *  Author                  :  Asif Kamal
 *	Date					:  01/15/2014
 ******************************************************************************/

package com.nds.droid.app.testcases.LiveStreamingClient;

import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceList;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.LiveStreamingClient.LiveStreamingClientHelper.DeviceDiscoveryHelper;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.ServiceListUpdateEvent;
import com.nds.epg.si.ServiceListUpdateListener;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.MediaServerSetting;
import com.nds.epg.system.MediaServerType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

public class LiveStreamingClientSuite extends Suite{

	/********************CONSTANTS FOR LiveStreamingClient TESTCASES*******************************/
	/*
	 *constant for zero value 
	 */
	public static final int ZERO_VALUE_MASK = 0;
	
	/*
	 *constant for ONE value 
	 */
	public static final int ONE_VALUE_MASK = 1;
	
	/*
	 *constant for two value 
	 */
	public static final int TWO_VALUE_MASK = 2;
	
	/*
	 *constant for thousand value 
	 */
	public static final int THOUSAND_VALUE_MASK = 1000;
	
	/*
	 *constant for zero index number 
	 */
	public static final int ZERO_INDEX_MASK = 0;
	
	/*
	 *constant for ONE index number 
	 */
	public static final int ONE_INDEX_MASK = 1;
	
	/*
	 *constant for zero wait time 
	 */
	public static final int ZERO_WAIT_TIME = 0;
	
	/*
	 *constant for test case stall wait time 
	 */
	public static final int STALL_WAIT_TIME = 1 * 60 * 1000;
	
	/*
	 *constant for STALL_IP_TO_ACQUIRE stall wait time 
	 */
	public static final int STALL_IP_TO_ACQUIRE = 1 * 60 * 1000;
	
	/*
	 *constant for WAIT_FOR_DEVICE_DISCOVERY wait time 
	 */
	public static final int WAIT_FOR_DEVICE_DISCOVERY = 1 * 60 * 1000;
	
	/*
	 *constant for waitTimeComplete operation wait time 
	 */
	public static final int WAIT_FOR_WTC_OPR = 30 * 1000;
	
	/*************************************************************************************************/
	
	private TimerManager timerManager = null;
	private LocalTimerListener localTimerListener = null;
	private DeviceDiscoveryHelper deviceDiscoveryHelper = null;
	private DLNADeviceHandler handler = null;
	private DLNADeviceList dlnaDeviceList = null;
	private DLNADevice dlnaDevice = null;
	private boolean isIPAcquired = false;
	private boolean isMediaServerPropSet = false;
	
	private NewServiceListUpdateListener newServiceListUpdateListener = null;
	
	public void init(TestCaseParam param) {
		TestLog.info("inside LiveStreamingSuite init()");
		deviceDiscoveryHelper = DeviceDiscoveryHelper.getInstance();
		timerManager = TimerManager.getInstace();

		try {
			timerManager.registerTimerListener(localTimerListener = new LocalTimerListener());
			stall(STALL_WAIT_TIME + WAIT_FOR_WTC_OPR);
			timerManager.setWaitTime(STALL_IP_TO_ACQUIRE);
		} catch (InvalidParameterException e) {
			TestLog.info("[LiveStreamingClientSuite][init()] InvalidParameterException : "
							+ e.getMessageId());
		}
		
		TestLog.info("leaving LiveStreamingSuite init()");
	}

	public void unInit() {
		System.out.println("inside LiveStreamingSuite uninit()");
		
		deviceDiscoveryHelper.destoyDeviceDiscovery(handler);
		
		timerManager = null;
		localTimerListener = null;
		deviceDiscoveryHelper = null;
		handler = null;
		dlnaDeviceList = null;
		dlnaDevice = null;
		
		System.out.println("leaving LiveStreamingSuite uninit()");
	}
	
	private class LocalTimerListener implements TimerListener {
		public void waitTimeComplete() {
			if(!isIPAcquired) {
				IPDiagnostics ipDiagnostics = null;
				int connectionStatus = -1;
				try {
					ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
					connectionStatus = ipDiagnostics.getIPConnectionStatus();
					TestLog.info("[LiveStreamingClientSuite][waitTimeComplete()] ConnectionStatus: "
									+ connectionStatus);
				} catch (IPException e) {
					TestLog.info("[LiveStreamingClientSuite][init()] InvalidParameterException : "
							+ e.getExceptionId());
				}
				if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
					isIPAcquired = true;
					
					handler = deviceDiscoveryHelper.getDeviceHandler();
					TestLog.info("Device discovery going to start");
					
					stall(STALL_WAIT_TIME + WAIT_FOR_WTC_OPR);// Wait for Device discovery
					timerManager.setWaitTime(WAIT_FOR_DEVICE_DISCOVERY);
					
					deviceDiscoveryHelper.startDeviceDiscovery(handler);
				}
			} 
			
			if(deviceDiscoveryHelper.isResultsReady() 
					&& isIPAcquired) {
				dlnaDeviceList = deviceDiscoveryHelper.getDeviceList();
				dlnaDevice = (DLNADevice) dlnaDeviceList.get(0);
				storeMGWUDNAndFriendlyName();
				
				if(isMediaServerPropSet) {
					try {
						SIManager.getInstance()
							.addServiceListUpdateListener(newServiceListUpdateListener = new NewServiceListUpdateListener());
						SystemManager.getInstance()
							.connectToMediaGateway();
						stall(STALL_WAIT_TIME);
					} catch (ControlException e) {
						TestLog.info("[LiveStreamingClientSuite][waitTimeComplete()] ControlException : "
								+ e.getExceptionID());
					}
				}
				
				if(timerManager != null) {
                	timerManager
                		.deRegisterTimerListener(localTimerListener);
                }
			}
			
		}
	}
	
	private void storeMGWUDNAndFriendlyName() {
		try {
			MediaServerSetting mediaServerSetting = SystemManager.getInstance()
														.getMediaServerSettings();
			if(mediaServerSetting != null
					&& mediaServerSetting.getfriendlyName() != null) {
				TestLog.info("Stored device name is :: " + mediaServerSetting.getfriendlyName());
				TestLog.info("Current device name is :: " + dlnaDevice.getFriendlyName());
				
				if(!dlnaDevice.getFriendlyName().equals(mediaServerSetting.getfriendlyName())) {
					TestLog.info("Friendly name has changed, so store it.");
					mediaServerSetting
						.setMediaServerType(MediaServerType.MEDIAGATEWAY_SERVER);
					mediaServerSetting
						.setUDN(dlnaDevice.getUDN());
					mediaServerSetting
						.setFriendlyName(dlnaDevice.getFriendlyName());
					SystemManager.getInstance()
						.setMediaServerSettings(mediaServerSetting);
				}
				isMediaServerPropSet = true;
			} else {
				TestLog.info("mediaServerSetting is null :: " + mediaServerSetting);
			}
			
		} catch (PersistentStoreException e) {
			TestLog.info("[LiveStreamingClientSuite][waitTimeComplete()] PersistentStoreException : "
					+ e.getExceptionID());
		}
	}

	private class NewServiceListUpdateListener implements ServiceListUpdateListener {
		boolean GOT_NIT = false, GOT_BAT = false;
		public void notifyServiceListUpdate(ServiceListUpdateEvent event) {
			TestLog.info("notifyServiceListUpdate in NewServiceListUpdateListener >>>");
			if ((event.getSource() == ServiceListUpdateEvent.SOURCE_HOME_NETWORK) 
					&& (event.getStatus() == ServiceListUpdateEvent.STATUS_SUCCESS)) {
				if(SIManager.NIT_TABLE_ID_MASK == (event.getTableType() & SIManager.NIT_TABLE_ID_MASK)) {
					GOT_NIT = true;
					TestLog.info("GOT NIT");
				}
				if(SIManager.BAT_TABLE_ID_MASK == (event.getTableType() & SIManager.BAT_TABLE_ID_MASK)) {
					GOT_BAT = true;
					TestLog.info("GOT BAT");
				}
				
				if(GOT_NIT && GOT_BAT) {
		            try {
		            	if(!SystemManager.getInstance().isSetupDone()) {
		            		TestLog.info("SystemManager.getInstance().isSetupDone() :: "+SystemManager.getInstance().isSetupDone());
		            		SystemManager.getInstance().setupDone();
		            	}
		                if(newServiceListUpdateListener != null) {
		                	SIManager.getInstance()
		                		.removeServiceListUpdateListener(newServiceListUpdateListener);
		                }
		                stall(ZERO_WAIT_TIME);
		            } catch(PersistentStoreException e) {
		            	TestLog.info("ERR: PersistentStoreException : "+e.getMessage());    
		            }
				}
			}
		}
	}
	
}
