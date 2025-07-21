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
 *  File Name           :  Wifi_InvalidEncryptionType.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to Setting invalid Encryption Type.
 *
 *
 ******************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.wifi.WifiAccessPointConfiguration;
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
 * 2.if it support configure Device in Master Mode following steps											*
 *   a.power off the device.																				*
 *   b.configure the device in Master Mode with valid Wifi Device and domain.								*
 *   c.power on the device.																					*
 *   																										*
 * 3.get WifiAccessPointConfiguration with Wifi Manager.													*
 * 																											*
 * 4.get Device WifiEncryption with WifiAccessPointConfiguration Wifi Manager 								*
 *   a.encryptionType is getting from xml																	*
 *  																										*
 * 5.set encryptionType using setSupportedEncryption with WifiEncryption.  									*
 *   																										*
 * 6.if IllegalArgumentException come TestCase is PASS														*
 *   																										*
 * 7.Remaining all case TestCase is FAIL																	*
 *  																										*
 ************************************************************************************************************/
public class WIFIACC_038_WifiEncryption_setEncryptionTypeInvalidEncryptionType extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	private WifiDevice wifiDevice = null;
	TestCaseParam tcp;
	WifiAccessPointConfiguration wifiAccessPointConfiguration = null;
	WifiEncryptionImpl wifiEncryption = null;
	boolean isMasterMode = false;
	
	int encryptionType;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		tcp = param;
		
		encryptionType = ParameterExtractor.getIntParamValue(tcp, "EncryptionType");
		
		wifiDevice = WifiACCSuite.wifiDevice;
		
		//Checking is this Device support MasterMode or not
		if( wifiDevice.getOperatingMode() == WifiDevice.WIFI_OPERATING_MODE_MASTER){
			
			//setting power mode  "off" for Device
			try {
				wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_OFF);
			} catch (IllegalArgumentException e1) {
				System.out.println("[WIFI:Wifi_InvalidEncryptionType][execute()] input Parameter for setPowerMode is invalid "+ e1.getMessage());
			} catch (WifiException e1) {
				if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
					System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device Handler is invalid "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
					System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device Power Same State[WIFI_POWER_MODE_OFF] "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
					System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device set Power mode failed "+ e1.getExceptionID()+":"+e1.getMessage());
				}
			}
			
			//configuring Device in MasterMode
			try {
				wifiManager.configureDevice(wifiDevice, wifiDevice.WIFI_OPERATING_MODE_MASTER, "NDS");
				System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device is Configured");
				isMasterMode = true;
			} catch (IllegalArgumentException e) {
				System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi operating mode is invalid ");
			} catch (NullPointerException e) {
				System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device is Null or Domain in null in Master Mode"+wifiDevice);
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.WIFI_DEVICE_CONFIGURATION_FAILED){
					System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device Configuration failed");
				}
			}
			
			//setting power mode  "on" for Device
			try {
				wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
			} catch (IllegalArgumentException e1) {
				System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] input Parameter for setPowerMode is invalid "+ e1.getMessage());
			} catch (WifiException e1) {
				if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
					System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device Handler is invalid "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
					System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device Power Same State[WIFI_POWER_MODE_ON] "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
					System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device set Power mode failed "+ e1.getExceptionID()+":"+e1.getMessage());
				}
			}				
			
		}else {
			
			System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device is not Support Master Mode");
			isMasterMode = false;
			
		}
				
		return isMasterMode;
	}
	
	public void execute() {
		
		//getting WifiAccessPointConfiguration from WifiManager
		try {
			wifiAccessPointConfiguration = (WifiAccessPointConfiguration) wifiManager.getAccessPointConfiguration();
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_GET_AP_COFIGURATION_FAILED){
				System.out.println("[WIFI:Wifi_InvalidEncryptionType][execute()] Getting Device WifiAccessPointConfiguration is failed ");
			}
		}
		
		if(wifiAccessPointConfiguration != null){
			//getting WifiEncryption from WifiAccessPointConfiguration
			wifiEncryption = (WifiEncryptionImpl) wifiAccessPointConfiguration.getSupportedEncryptionInfo();
			
			if (wifiEncryption != null) {
				//setting new Encryption Type
				try {
					wifiEncryption.setSupportedEncryption(encryptionType);
				} catch (IllegalArgumentException e) {
					setResult(PASS);
					System.out.println("[WIFI:Wifi_InvalidEncryptionType][execute] Setting Device WifiAccessPointConfiguration is failed "+ encryptionType);
				}
				
			} else {
				setResult(FAIL);
				System.out.println("[WIFI:Wifi_InvalidEncryptionType][execute] Getting WifiEncryption from WifiAccessPointConfiguration");
			}
		}else{
			setResult(FAIL);
			System.out.println("[WIFI:Wifi_InvalidEncryptionType][init()] Wifi Device Access Point Configuration is null"+wifiAccessPointConfiguration);
		}
	    
		setResult(FAIL);
		
	}

	
	public void unInit() {
		
		tcp = null;
		wifiManager = null;
		wifiDevice = null;
		wifiAccessPointConfiguration = null;
		wifiEncryption = null;
		isMasterMode = false;
				
	}

}
