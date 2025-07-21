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
 *  File Name           :  WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide testing invalid setAccessPointConfiguration method in WifiManager with wifiAccessPointConfiguration is null.
 *
 *
 ******************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.wifi.WifiAccessPointConfiguration;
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
 *   b.configure the device in Master Mode with valid WifiDevice and domain.								*
 *   c.power on the device.																					*
 *   																										*
 * 3.Get WifiAccessPointConfiguration using getWifiAccessPointConfiguration method in WifiManager.			*
 * 					`																						*
 * 4.SetAccessPointConfiguration the device with WifiManager with following steps.							*
 *   a.power off the device.																				*
 *   b.configure the device using  setAccessPointConfiguration method in WifiManager.						*
 * 																											*
 * 5.If NullPointerException come in  setAccessPointConfiguration method in WifiManager TestCase is PASS.	*
 * 																											*
 * 6.Remaining all cases TestCase is FAIL.																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null extends TestCase {
	
	private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
	WifiAccessPointConfiguration wifiAccessPointConfiguration ;
	
	TestCaseParam tcp = null;
	
	boolean isPowerModeOn = true;
	
	int powerMode = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		tcp = param;
		
		//configuring WifiDevice to MasterMode
		return WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode);
	}

	
	
	public void execute() {
		
		wifiAccessPointConfiguration = null; 
		
		//getting Power Mode of Device
		try {
			 powerMode = wifiManager.getPowerMode();
			 System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][execute()] Wifi Device Current Power Mode is : "+powerMode);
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
				System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][execute()] Wifi Device is set Power Mode OFF");
			} catch (IllegalArgumentException e1) {
				setResult(FAIL);
				System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][execute()] input Parameter for setPowerMode is invalid ");
			} catch (WifiException e1) {
				if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
					setResult(FAIL);
					System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][execute()] Wifi Device Handler is invalid ");
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
					setResult(FAIL);
					System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][execute()] Wifi Device Power Same State[WIFI_POWER_MODE_OFF] ");
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
					setResult(FAIL);
					System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][execute()] Wifi Device set Power mode failed ");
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
					System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][execute()] Setting Wifi Access Point Configuration with Power Mode On");
				}else if(e.getExceptionID() == WifiException.WIFI_SET_AP_COFIGURATION_FAILED){
					setResult(FAIL);
					System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][execute()] Setting Wifi Access Point Configuration Failed");
				}
			} catch(NullPointerException e){
				setResult(PASS);
				System.out.println("[WIFIACC_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][execute()] WifiAccessPointConfiguration is null"+wifiAccessPointConfiguration);
			}
		}
				
		setResult(FAIL);
		
	}

	public void unInit() {
	
		wifiAccessPointConfiguration = null;
		wifiManager = null;
		tcp = null;
		
		if(!isPowerModeOn){
			//setting power mode  "on" for Device
			try {
				wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
				isPowerModeOn = true;
			} catch (IllegalArgumentException e1) {
				System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][unInit()] input Parameter for setPowerMode is invalid "+ e1.getMessage());
			} catch (WifiException e1) {
				if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
					System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][unInit()] Wifi Device Handler is invalid "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
					System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][unInit()] Wifi Device Power Same State[WIFI_POWER_MODE_ON] "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
					System.out.println("[WIFIACC_018_WifiMgr_SetWifiAPcfgInvalidWifiAPcfg_Null][unInit()] Wifi Device set Power mode failed "+ e1.getExceptionID()+":"+e1.getMessage());
				}
			}
		}	
		
		isPowerModeOn = true;
		
	}
}
