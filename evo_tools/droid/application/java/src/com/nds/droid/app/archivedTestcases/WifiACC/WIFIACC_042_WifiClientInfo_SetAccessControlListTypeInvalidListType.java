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
 *  File Name           :  WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to check setAccessControlListType with invalid AccessControlListType method in WifiClientInfo.
 *
 *
 ******************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.wifi.WifiClientInfo;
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
 * 3.get AccessControlListType using xml.																	*
 * 					`																						*
 * 3.Create WifiClientInfo.																					*
 * 					`																						*
 * 4.Set AccessControlListType 																				*
 * 																											*
 * 5.If IllegalArgumentException, then TestCase PASS. Else TestCase FAIL.									*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	private WifiDevice wifiDevice = null;
	
	TestCaseParam tcp;
	
	boolean isMasterMode = false;
	boolean isPowerModeOn = true;
	
	
	WifiClientInfoListImpl wifiClientInfoList = null;
	WifiClientInfo client = null;
	
	String accessListTypeString;
	int accessListType;
	
	int powerMode = 0;

	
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
				 System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device Current Power Mode is : "+powerMode);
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
					System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device is set Power Mode OFF");
				} catch (IllegalArgumentException e1) {
					System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] input Parameter for setPowerMode is invalid ");
				} catch (WifiException e1) {
					if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
						System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device Handler is invalid ");
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
						System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device Power Same State[WIFI_POWER_MODE_OFF] ");
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
						System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device set Power mode failed ");
					}
				}	
			}		
			
			if (!isPowerModeOn) {
				//configuring Device in MasterMode
				try {
					wifiManager.configureDevice(wifiDevice, wifiDevice.WIFI_OPERATING_MODE_MASTER, "NDS");
					isMasterMode = true;
					System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device is Configured");
				} catch (IllegalArgumentException e) {
					System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi operating mode is invalid ");
				} catch (NullPointerException e) {
					System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device is Null or Domain in null in Master Mode"+wifiDevice);
				} catch (WifiException e) {
					if(e.getExceptionID() == WifiException.WIFI_DEVICE_CONFIGURATION_FAILED){
						System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device Configuration failed");
					}
				}
			}
			
			if(!isPowerModeOn){
				//setting power mode  "on" for Device
				try {
					wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
					isPowerModeOn = true;
				} catch (IllegalArgumentException e1) {
					System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] input Parameter for setPowerMode is invalid "+ e1.getMessage());
				} catch (WifiException e1) {
					if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
						System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device Handler is invalid "+ e1.getExceptionID()+":"+e1.getMessage());
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
						System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device Power Same State[WIFI_POWER_MODE_ON] "+ e1.getExceptionID()+":"+e1.getMessage());
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
						System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device set Power mode failed "+ e1.getExceptionID()+":"+e1.getMessage());
					}
				}
			}				
			
		}else {
			
			System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][init()] Wifi Device is not Support Master Mode");
			isMasterMode = false;
			
		}
		
		return isMasterMode && isPowerModeOn;
	}
	
	public void execute() {
		
		//created new client
		client = new WifiClientInfo();
		try {
			client.setAccessControlType(accessListType);
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			setResult(PASS);
			System.out.println("[WIFIACC_042_WifiClientInfo_SetAccessControlListTypeInvalidListType][execute()] AccessControlListType is invalid"+ accessListType);
		}		
		
		setResult(FAIL);
	}
	
	public void unInit() {
		

		tcp = null;
		
		wifiManager = null;
		wifiDevice = null;
		wifiClientInfoList = null;
		client = null;
		
		isMasterMode = false;
		isPowerModeOn = true;
		
		accessListTypeString = null;
		
		
		
	}

}
