/* ****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  WiFi 
 *  Task/Module Name    :  Proj.com.nds.droid.app.testcases.Wifi
 *  File Name           :  WIFIACC_040_WifiClientInfo_GetAccessControlListType.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to get AccessControlList method in WifiClientInfo.
 *
 *
 ******************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.wifi.WifiClientInfo;
import com.nds.core.wifi.WifiClientInfoList;
import com.nds.core.wifi.WifiClientInfoListImpl;
import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;

/* **********************************************************************************************************
 *  																										*
 * 1.Check The Device is supporting Master Mode or not.														*
 * 																											*
 * 2.If it support configure Device in Master Mode following steps											*
 *   a.power off the device.																				*
 *   b.configure the device in Master Mode with valid Wifi Device and domain.								*
 *   c.power on the device.																					*
 * 																											*
 * 3.Get WifiClientInfoList with Wifi Manager.																*
 * 					`																						*
 * 4.Check getWifiClientInfoList is empty or not. If empty, added WifiClientInfo to WifiClientInfoList 		*
 * 																											*
 * 5.Get WifiClientInfoList with Wifi Manager.																*
 * 																											*
 * 6.Getting WifiClientInfo from WifiClientInfoList.														*
 * 																											*
 * 7.Getting AccessControlType using getAccessControlType method in WifiClientInfo							*
 *																											*
 * 8.If No exception, then TestCase PASS. Else TestCase FAIL.												*
 *  																										*  																										*
 ************************************************************************************************************/

public class WIFIACC_040_WifiClientInfo_GetAccessControlListType extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	private WifiDevice wifiDevice = null;
	
	TestCaseParam tcp;
	WifiClientInfoList wifiClientInfoList = null;
	WifiClientInfo client = null;
	
	
	boolean isAccessListEmpty = true;
	boolean isAdded = false;
	boolean isMasterMode = false;
	boolean isPowerModeOn = true;
	
	String accessListTypeString = null;
	
	int powerMode = 0;
	int accessListType = -1;
		
	public boolean init(String sequenceId, TestCaseParam param) {

		tcp = param;
		
		accessListTypeString = ParameterExtractor.getStringParamValue(tcp, accessListTypeString);
		accessListType = WifiACCSuite.convertStringtoInt(accessListTypeString);
				
		wifiDevice = WifiACCSuite.wifiDevice;
		
		
		//Checking is this Device support MasterMode or not
		if( wifiDevice.getOperatingMode() == WifiDevice.WIFI_OPERATING_MODE_MASTER){
			
			//getting Power Mode of Device
			try {
				 powerMode = wifiManager.getPowerMode();
				 System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device Current Power Mode is : "+powerMode);
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.INVALID_POWER_MODE){
					System.out.println("Invalid Power Mode");
				}
			}
			
			//if it is in Power Mode OFF then set to Power Mode OFF
			if(powerMode == WifiManager.WIFI_POWER_MODE_OFF){
				isPowerModeOn = false; 
			}else{
				//setting power mode  "off" for Device
				try {
					wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_OFF);
					isPowerModeOn = false;
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device is set Power Mode OFF");
				} catch (IllegalArgumentException e1) {
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] input Parameter for setPowerMode is invalid ");
				} catch (WifiException e1) {
					if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
						System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device Handler is invalid ");
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
						System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device Power Same State[WIFI_POWER_MODE_OFF] ");
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
						System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device set Power mode failed ");
					}
				}	
			}		
			
			if (!isPowerModeOn) {
				//configuring Device in MasterMode
				try {
					wifiManager.configureDevice(wifiDevice, wifiDevice.WIFI_OPERATING_MODE_MASTER, "NDS");
					isMasterMode = true;
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device is Configured");
				} catch (IllegalArgumentException e) {
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi operating mode is invalid ");
				} catch (NullPointerException e) {
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device is Null or Domain in null in Master Mode"+wifiDevice);
				} catch (WifiException e) {
					if(e.getExceptionID() == WifiException.WIFI_DEVICE_CONFIGURATION_FAILED){
						System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device Configuration failed");
					}
				}
			}
			
			if(!isPowerModeOn){
				//setting power mode  "on" for Device
				try {
					wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
					isPowerModeOn = true;
				} catch (IllegalArgumentException e1) {
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] input Parameter for setPowerMode is invalid "+ e1.getMessage());
				} catch (WifiException e1) {
					if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
						System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device Handler is invalid "+ e1.getExceptionID()+":"+e1.getMessage());
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
						System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device Power Same State[WIFI_POWER_MODE_ON] "+ e1.getExceptionID()+":"+e1.getMessage());
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
						System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device set Power mode failed "+ e1.getExceptionID()+":"+e1.getMessage());
					}
				}
			}				
			
		}else {
			
			System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Device is not Support Master Mode");
			isMasterMode = false;
			
		}
		
		if(isMasterMode && isPowerModeOn){
			
			//getting WifiClientInfoList from WifiManager using getWifiClientInfoList method
			try {
				wifiClientInfoList = (WifiClientInfoListImpl) wifiManager.getWifiClientInfoList(accessListType); //WifiClientInfoList.WIFI_CLIENT_INFO_WHITE_LIST
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_CREATION_FAILED){
					setResult(FAIL);
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Wifi Client Info Lisr Creation failed");
				}
			} catch (IllegalArgumentException e) {
				setResult(FAIL);
				System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] AccessListType is Valid  "+ accessListType);
			}
			
		   //Checking for WifiClientInfoList is empty or not.If empty add WifiClientInfo to Access List.
			if(wifiClientInfoList.size() > 0){
				isAccessListEmpty = false;
			}else {
				//created new client
				client = new WifiClientInfo();
				
				byte[] macAddress = {11,11,11,11,11,11};
				
				try {
					client.setMACAddress(macAddress);
				} catch (IllegalArgumentException e) {
					setResult(FAIL);
					macAddress = null;
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] MacAddress is invalid  "+macAddress);
				}
				
				try {
					client.setAccessControlType(accessListType);
				} catch (IllegalArgumentException e) {
					setResult(FAIL);
					macAddress = null;
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] AccessListType is invalid  "+ accessListType);
				}
				
				//checking Access List size is max(10) or not and then added WifiClientInfo to WifiClientInfoList
				if(wifiClientInfoList.size() < 10){
					
					try {
						isAdded = wifiClientInfoList.add(client);
					} catch (NullPointerException e) {
						isAdded = false;
						System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] client object is null"+ client);
					} catch (ClassCastException ce) {
						isAdded = false;
						System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] ClassCast is invalid");
					}
					
					if(isAdded){
						
						//commited changes
						try {
							wifiClientInfoList.commit();
							isAdded = true;
						} catch (WifiException e) {
							
							if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
								isAdded = false;
								System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
							}
						}
						
					}else{
						isAdded = false;
						System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Adding WifiClientInfo into is failed WifiClientInfoList");
					}
					
				}else{
					isAdded = false;
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] WifiClientInfoList is Full");
				}
				
				if(isAdded){
					isAccessListEmpty = false;
				}else{
					isAccessListEmpty = true;
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] Adding WifiCleient to WifiClientInfoList is not sucessfull");
				}
				
			}
			
		}else{
			isAccessListEmpty = true;
			System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] WifiDevice is failed to keep in Master Mode");
		}
		
		if (!isAccessListEmpty) {
			//getting WifiClientInfo
			try {
				wifiClientInfoList = wifiManager.getWifiClientInfoList(accessListType);
			} catch (IllegalArgumentException e) {
				isAccessListEmpty = true;
				System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] AccessListType is invalid "+ accessListType);
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_CREATION_FAILED){
					isAccessListEmpty = true;
					System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] get Wifi Client Info List creation Failed");
				}
			}
			
			if(wifiClientInfoList != null){
				if(wifiClientInfoList.size() >0){
					client = (WifiClientInfo) wifiClientInfoList.get(0);
					isAccessListEmpty = false;
				}
			}
		} else {
			isAccessListEmpty = true;
			System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][init()] get Wifi Client Info List is Null"+wifiClientInfoList);
		}
		
		return !isAccessListEmpty;
	
	}
	
	public void execute() {
		int type = -1;
		if(client != null){
			type = client.getAccessControlType();
			System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][execute()] Wifi Client Access Control Type"+type);
			if(type != -1){
				setResult(PASS);
			}
		}else{
			setResult(FAIL);
			System.out.println("[WIFIACC_040_WifiClientInfo_GetAccessControlListType][execute()] Wifi Client is Null"+client);
		}
	
	}

	
	public void unInit() {
		
		tcp = null;
		wifiManager = null;
		wifiDevice = null;
		wifiClientInfoList = null;
		client = null;
		
		isMasterMode = false;
		isAccessListEmpty = true;
		isAdded = false;
		isMasterMode = false;
		isPowerModeOn = true;
		
		accessListTypeString = null;


	}
	
}
