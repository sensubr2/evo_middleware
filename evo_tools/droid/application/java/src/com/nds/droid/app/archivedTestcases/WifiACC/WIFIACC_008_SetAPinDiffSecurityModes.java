/* *******************************************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *********************************************************************************************************
 *
 *  Project Name        :  WiFi 
 *  Task/Module Name    :  Proj.com.nds.droid.app.testcases.Wifi
 *  File Name           :  WIFIACC_008_SetAPinDiffSecurityModes.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide Setting the Access Point in different Securities Mode.
 *
 *    without AcessList			White AcessList				  Black AcessList
 *  --------------------	--------------------------     -------------------------
 *  no security				  no security					  no security
 *  wep64 open				  wep64 open					  wep64 open
 *  wep64 sharedkey			  wep64 sharedkey				  wep64 sharedkey
 *  wep128 open				  wep128 open					  wep128 open
 *  wep128 sharedkey		  wep128 sharedkey			      wep128 sharedkey
 *  wap/wap2 presharedkey	  wap/wap2 presharedkey           wap/wap2 presharedkey
 *********************************************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.wifi.WifiAccessPointConfigurationImpl;
import com.nds.core.wifi.WifiClientInfo;
import com.nds.core.wifi.WifiClientInfoListImpl;
import com.nds.core.wifi.WifiClientInfoListener;
import com.nds.core.wifi.WifiClientStatusEvent;
import com.nds.core.wifi.WifiConnectionInfo;
import com.nds.core.wifi.WifiEncryptionImpl;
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
 * 5.Configure WifiDevice to Access Control List Type														*
 * 																											*
 * 6.Getting WifiAccessPointConfiguration from WifiManager													*
 * 																											*
 * 7.Getting supported EncryptionInfo from WifiAccessPointConfiguration.									*
 *																											*
 * 8.Setting supported EncryptionType to EncryptionInfo														*
 *																											*
 * 9.Setting SSID/name to EncryptionInfo																	*
 *																											*
 * 10.Setting EncryptionInfo to WifiAccessPointConfiguration												*
 *																											*
 * 11.Setting Encryption Key to WifiAccessPointCofiguration													*
 *																											*
 * 12.Setting WEP authentication algorithm type 															*
 *																											*  
 * 13.SetAccessPointConfiguration the device with Wifi Manager with following steps.						*
 *   a.power off the device.																				*
 *   b.configure the device using  setAccessPointConfiguration method in Wifi Manager.						*
 *   c.power on the device.																					*
 *   																										*
 * 14.Register Listener to WifiManager		 																*
 * 																											*
 * 15.InListener Class if event status is "Associated" TestCase is PASS.									*
 *    																										*
 * 16.DeRegister Listener.   																				*
 *  																										*  																										*
 ************************************************************************************************************/

public class WIFIACC_008_SetAPinDiffSecurityModes extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	
	
	TestCaseParam tcp;
	WifiClientInfoListImpl wifiClientInfoList = null;
	WifiClientInfo client = null;
	WifiAccessPointConfigurationImpl wifiAccessPointConfiguration = null;
	WifiEncryptionImpl wifiEncryption = null;
	WifiClientInfoListenerImpl listener = new WifiClientInfoListenerImpl();
	
	boolean isAdded = false;
	boolean isAccessListEmpty = true;
	boolean isPowerModeOn = true;
	
	
	String accessListTypeString = null;
	String encryptionTypeString = null;
	String authenticationAlgorithmTypeString = null;
	String devicePassword = null;
	
	int powerMode = -1;
	
	int authenticationAlgorithmType;
	int accessListType;
	int encryptionType;
	
	byte[] devicePass = null;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {

		System.out.println("[WIFIACC_008_SetAPinDiffSecurityModes][init()] Enter into init()");
		
		tcp = param;
		
		accessListTypeString = ParameterExtractor.getStringParamValue(tcp, "AccessListType");
		accessListType = WifiACCSuite.convertStringtoInt(accessListTypeString);
		
		encryptionTypeString = ParameterExtractor.getStringParamValue(tcp, "EncryptionType");
		encryptionType = WifiACCSuite.convertStringtoInt(encryptionTypeString);
		
		authenticationAlgorithmTypeString = ParameterExtractor.getStringParamValue(tcp,"AuthenticationAlgorithmType");
		authenticationAlgorithmType = WifiACCSuite.convertStringtoInt(authenticationAlgorithmTypeString);
		
		devicePassword = ParameterExtractor.getStringParamValue(tcp, "Device Password");
		
		//configuring WifiDevice to MasterMode
		if(WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode)){
			
			//getting WifiClientInfoList from WifiManager using getWifiClientInfoList method
			try {
				wifiClientInfoList = (WifiClientInfoListImpl) wifiManager.getWifiClientInfoList(accessListType); //WifiClientInfoList.WIFI_CLIENT_INFO_WHITE_LIST
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_CREATION_FAILED){
				setResult(FAIL);
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] Wifi Client Info Lisr Creation failed");
				}
			} catch (IllegalArgumentException e) {
				setResult(FAIL);
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] AccessListType is Valid  "+ accessListType);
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
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] MacAddress is invalid  "+macAddress);
				}
				
				try {
					client.setAccessControlType(accessListType);
				} catch (IllegalArgumentException e) {
					setResult(FAIL);
					macAddress = null;
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] AccessListType is invalid  "+ accessListType);
				}
				
				//checking Access List size is max(10) or not and then added WifiClientInfo to WifiClientInfoList
				if(wifiClientInfoList.size() < 10){
					
					try {
						isAdded = wifiClientInfoList.add(client);
					} catch (NullPointerException e) {
						isAdded = false;
						System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] client object is null"+ client);
					} catch (ClassCastException ce) {
						isAdded = false;
						System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] ClassCast is invalid");
					}
					
					if(isAdded){
						
						//commited changes
						try {
							wifiClientInfoList.commit();
							isAdded = true;
						} catch (WifiException e) {
							
							if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
								isAdded = false;
								System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
							}
						}
						
					}else{
						isAdded = false;
						System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] Adding WifiClientInfo into is failed WifiClientInfoList");
					}
					
				}else{
					isAdded = false;
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] WifiClientInfoList is Full");
				}
				
				if(isAdded){
					isAccessListEmpty = false;
				}else{
					isAccessListEmpty = true;
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] Adding WifiCleient to WifiClientInfoList is not sucessfull");
				}
				
			}
			
		}else{
			isAccessListEmpty = true;
			System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][init()] WifiDevice is failed to keep in Master Mode");
		}
			
		System.out.println("[WIFIACC_008_SetAPinDiffSecurityModes][init()] Exit from init()"+isAccessListEmpty);
		
		return !isAccessListEmpty;
		
	
	}
	
	
	public void execute() {
	
		System.out.println("[WIFIACC_008_SetAPinDiffSecurityModes][execute()] Enter into execute()");
		
		//configure to Access Control List
		try {
			
			wifiManager.configureAccessControlList(accessListType, true);						
		} catch (WifiException e) {
			setResult(FAIL);
			if(e.getExceptionID() == WifiException.WIFI_ACL_CONFIGUTRATION_FAILED){
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Wifi Access List Configuration is failed");
			}
		} catch (IllegalArgumentException e) {
			setResult(FAIL);
			System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] AccessList Type is not valid");			
		}
			
		//getting WifiAccessPointConfiguration from WifiManager
		try {
			wifiAccessPointConfiguration = (WifiAccessPointConfigurationImpl) wifiManager.getAccessPointConfiguration();
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_GET_AP_COFIGURATION_FAILED){
				setResult(FAIL);
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Getting Wifi Access Point Configuration Failed"+wifiAccessPointConfiguration);
			}
		}
		
		//getting supported EncryptionInfo
		wifiEncryption = (WifiEncryptionImpl) wifiAccessPointConfiguration.getSupportedEncryptionInfo();
		
		//setting supported EncryptionType
		try {
			wifiEncryption.setSupportedEncryption(encryptionType);
		} catch (IllegalArgumentException e) {
			setResult(FAIL);
			System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Setting Supported Encryption Failed"+encryptionType);
		}
		
		//set SSID/name
		try {
			wifiAccessPointConfiguration.setName("WifiMaster");
		} catch (NullPointerException e) {
			setResult(FAIL);
			System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Setting SSID/Name Failed");
		}
					
		//setting Encryption
		try {
			wifiAccessPointConfiguration.setEncryptionInfo(wifiEncryption);
		} catch (NullPointerException e) {
			setResult(FAIL);
			System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Setting EncryptionInfo Failed"+wifiEncryption);
		}
		
		//checking for different encryption types	
		if ((encryptionType == WifiConnectionInfo.WIFI_ENCRYPTION_WEP64)||(encryptionType == WifiConnectionInfo.WIFI_ENCRYPTION_WEP128)) {
			
			//setting Encryption Key
			try {
				devicePass = WifiACCSuite.hex2Byte(devicePassword);
				wifiAccessPointConfiguration.setEncryptionKey(devicePass);
			} catch (NullPointerException e) {
				setResult(FAIL);
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Setting Wep64/128 Encryption Key Failed"+ devicePass);
			}
			
			//setting WEP authentication algorithm type
			try {
				wifiAccessPointConfiguration.setWEPAuthAlgo(authenticationAlgorithmType);
			} catch (IllegalArgumentException e) {
				setResult(FAIL);
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Setting WEP Authentication Algorithm Failed"+authenticationAlgorithmType);
			}
			
			
		} else if ((encryptionType == WifiConnectionInfo.WIFI_ENCRYPTION_WPA)||(encryptionType == WifiConnectionInfo.WIFI_ENCRYPTION_WPA2)) {
			
			//setting Encryption Key
			try {
				devicePass = WifiACCSuite.hex2Byte(devicePassword);
				wifiAccessPointConfiguration.setEncryptionKey(devicePass);
			} catch (NullPointerException e) {
				setResult(FAIL);
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Setting Wpa/Wpa2 Encryption Key Failed"+ devicePass);
			}
			
		} else if (encryptionType == WifiConnectionInfo.WIFI_ENCRYPTION_NONE) {
			
		}
			
		//getting Power Mode of Device
		try {
			 powerMode = wifiManager.getPowerMode();
			 System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Wifi Device Current Power Mode is : "+powerMode);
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
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Wifi Device is set Power Mode OFF");
			} catch (IllegalArgumentException e1) {
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] input Parameter for setPowerMode is invalid ");
			} catch (WifiException e1) {
				if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Wifi Device Handler is invalid ");
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Wifi Device Power Same State[WIFI_POWER_MODE_OFF] ");
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Wifi Device set Power mode failed ");
				}
			}	
		}		
		
		if (!isPowerModeOn) {
			//setting WifiAccessPointConfiguration
			try {
				wifiManager.setAccessPointConfiguration(wifiAccessPointConfiguration);
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.WIFI_SET_AP_COFIGURATION_WITH_POWER_MODE_ON){
					setResult(FAIL);
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Setting Wifi Access Point Configuration with Power Mode On");
				}else if(e.getExceptionID() == WifiException.WIFI_SET_AP_COFIGURATION_FAILED){
					setResult(FAIL);
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Setting Wifi Access Point Configuration Failed");
				}
			} catch(NullPointerException e){
				setResult(PASS);
				System.out.println("[WIFIACC_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][execute()] WifiAccessPointConfiguration is null"+wifiAccessPointConfiguration);
			}
		}
		
		if(!isPowerModeOn){
			//setting power mode  "on" for Device
			try {
				wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
				isPowerModeOn = true;
			} catch (IllegalArgumentException e1) {
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] input Parameter for setPowerMode is invalid "+ e1.getMessage());
			} catch (WifiException e1) {
				if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Wifi Device Handler is invalid "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Wifi Device Power Same State[WIFI_POWER_MODE_ON] "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
					System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Wifi Device set Power mode failed "+ e1.getExceptionID()+":"+e1.getMessage());
				}
			}
		}	
		
		//Register Listener
		try {
			wifiManager.addWifiClientInfoListener(listener);
		} catch (NullPointerException e) {
			setResult(FAIL);
			System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][execute()] Add Wifi Client Info Listener Failed"+listener);
		}
		
		stall(WifiACCSuite.WAITING_TIME_FOR_CLIENT);
		
		System.out.println("[WIFIACC_008_SetAPinDiffSecurityModes][execute()] Exit from execute()");
		
		
	}

	private class WifiClientInfoListenerImpl implements WifiClientInfoListener{
		
		public void notifyWifiClientStatus(WifiClientStatusEvent event){
			if(event.getStatus() == WifiClientStatusEvent.WIFI_STATION_ASSOCIATED){
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][notifyWifiClientStatus()] NEW DEVICE ASSOCIATED");
			}else{
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][notifyWifiClientStatus()] DEVICE De-ASSOCIATED");
			}
			stall(0);
		}
	}

	public void unInit() {
	
		System.out.println("[WIFIACC_008_SetAPinDiffSecurityModes][unInit()] Enter into unInit()");
		
		encryptionTypeString = null;
		authenticationAlgorithmTypeString = null;
				
		tcp = null;
		client = null;
		wifiClientInfoList = null;
		wifiAccessPointConfiguration = null;
		wifiEncryption = null;
				
		isAdded = false;
		isAccessListEmpty = true;
		isPowerModeOn = true;
		
		accessListTypeString = null;
		encryptionTypeString = null;
		authenticationAlgorithmTypeString = null;
		devicePassword = null;
		
		devicePass = null;
		
		//Remove Listener
		if(listener != null){
			
			try {
				wifiManager.removeWifiClientInfoListener(listener);
			} catch (NullPointerException e) {
				System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][unInit()] Remove Wifi Client Info Listener Failed"+listener);
			}
			
		}else{
			System.out.println("[WIFI:WIFIACC_008_SetAPinDiffSecurityModes][unInit()] WifiClientInfo is not created Properly"+listener);
		}

		wifiManager = null;
		listener = null;
		
		System.out.println("[WIFIACC_008_SetAPinDiffSecurityModes][unInit()] Exit into unInit()");
		
	}

}
