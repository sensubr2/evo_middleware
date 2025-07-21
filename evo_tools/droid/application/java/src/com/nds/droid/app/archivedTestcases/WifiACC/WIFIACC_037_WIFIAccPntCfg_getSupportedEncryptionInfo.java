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
 *  File Name           :  WIFIACC_028_WIFIAccPntCfg_getSupportedEncryptionInfo.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to Setting WEP authentication Encryption Type with invalid AuthenticationType.
 *
 *
 ******************************************************************************/

package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.wifi.WifiAccessPointConfigurationImpl;
import com.nds.core.wifi.WifiEncryption;
import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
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
 *   																										*
 * 3.Get WifiAccessPointConfiguration with Wifi Manager.													*
 * 																											*
 * 4.Get AccessPoint WifiEncryption using getSupportedEncryptionInfo with WifiAccessPointConfiguration.		*
 * 																											*
 * 5.If  WifiEncryption is not null and instance of WifiEcryption , then TestCase is is PASS.				*
 * Else TestCase is FAIL.																					*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_037_WIFIAccPntCfg_getSupportedEncryptionInfo extends
		TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	private WifiDevice wifiDevice = null;
	TestCaseParam tcp;
	WifiAccessPointConfigurationImpl wifiAccessPointConfiguration = null;
	WifiEncryption wifiEncryption = null;

	
	boolean isMasterMode = false;
	boolean isPowerModeOn = true;
	
	int powerMode = 0;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		tcp = param;
				
		wifiDevice = WifiACCSuite.wifiDevice;
		
		//Checking is this Device support MasterMode or not
		if( wifiDevice.getOperatingMode() == WifiDevice.WIFI_OPERATING_MODE_MASTER){
			
			//getting Power Mode of Device
			try {
				 powerMode = wifiManager.getPowerMode();
				 System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device Current Power Mode is : "+powerMode);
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
					System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device is set Power Mode OFF");
				} catch (IllegalArgumentException e1) {
					System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] input Parameter for setPowerMode is invalid ");
				} catch (WifiException e1) {
					if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
						System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device Handler is invalid ");
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
						System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device Power Same State[WIFI_POWER_MODE_OFF] ");
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
						System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device set Power mode failed ");
					}
				}	
			}		
			
			if (!isPowerModeOn) {
				
				//configuring Device in MasterMode
				try {
					wifiManager.configureDevice(wifiDevice, wifiDevice.WIFI_OPERATING_MODE_MASTER, "NDS");
					isMasterMode = true;
					System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device is Configured");
				} catch (IllegalArgumentException e) {
					System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi operating mode is invalid ");
				} catch (NullPointerException e) {
					System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device is Null or Domain in null in Master Mode"+wifiDevice);
				} catch (WifiException e) {
					if(e.getExceptionID() == WifiException.WIFI_DEVICE_CONFIGURATION_FAILED){
						System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device Configuration failed");
					}
				}
			}
			
			if(!isPowerModeOn){
				
				//setting power mode  "on" for Device
				try {
					wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
					isPowerModeOn = true;
				} catch (IllegalArgumentException e1) {
					System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] input Parameter for setPowerMode is invalid "+ e1.getMessage());
				} catch (WifiException e1) {
					if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
						System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device Handler is invalid "+ e1.getExceptionID()+":"+e1.getMessage());
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
						System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device Power Same State[WIFI_POWER_MODE_ON] "+ e1.getExceptionID()+":"+e1.getMessage());
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
						System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device set Power mode failed "+ e1.getExceptionID()+":"+e1.getMessage());
					}
				}
			}				
			
		}else {
			
			System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][init()] Wifi Device is not Support Master Mode");
			isMasterMode = false;
			
		}	
		
		return isMasterMode && isPowerModeOn;
	}
	
	public void execute() {
		
		//getting WifiAccessPointConfiguration from WifiManager
		try {
			wifiAccessPointConfiguration = (WifiAccessPointConfigurationImpl) wifiManager.getAccessPointConfiguration();
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_GET_AP_COFIGURATION_FAILED){
				setResult(FAIL);
				System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][execute()] Getting Wifi Access Point Configuration Failed"+wifiAccessPointConfiguration);
			}
		}
		
		if(wifiAccessPointConfiguration != null){
			
			//getting AccessPoint Support Encryption Information
			wifiEncryption = wifiAccessPointConfiguration.getSupportedEncryptionInfo();
			
			System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][execute()] WifiAccessPoint Support Encryption Information "+ wifiEncryption);
			
			if((wifiEncryption != null) && (wifiEncryption instanceof WifiEncryption)){
				setResult(PASS);
				printEncryptionInformation(wifiEncryption);
			}else{
				setResult(FAIL);
				System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][execute()] WifiAccessPoint getting Support Encryption Information is failed"+ wifiEncryption);
			}
				
		}else{
			setResult(FAIL);
			System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][execute()] Getting WifiAccessPointConfiguration from WifiManager is failed"+wifiAccessPointConfiguration);
		}
						
	}

	
	public void unInit() {
		
		tcp = null;
		wifiManager = null;
		wifiDevice = null;
		wifiAccessPointConfiguration = null;
				
		isMasterMode = false;
		isPowerModeOn = true;
		
	}
	
	public void printEncryptionInformation(WifiEncryption encryption){
		System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][printEncryptionInformation()] WifiAccessPoint Encryption Information : ");
		System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][printEncryptionInformation()] Authentication Suite : "+encryption.getAuthenticationSuite());
		System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][printEncryptionInformation()] Group Chipers : "+encryption.getGroupCiphers());
		System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][printEncryptionInformation()] Pairwise Ciphers : "+encryption.getPairwiseCiphers());
		System.out.println("[WIFIACC_027_WIFIAccPntCfg_getStandard][printEncryptionInformation()] Supported Encryption : "+encryption.getSupportedEncryption());
	}
	
}


