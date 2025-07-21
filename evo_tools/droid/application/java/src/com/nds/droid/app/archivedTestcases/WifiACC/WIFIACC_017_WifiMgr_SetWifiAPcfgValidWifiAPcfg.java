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
 *  File Name           :  WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide testing valid setAccessPointConfiguration method in WifiManager.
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
 *   c.power on the device.																					*
 * 																											*
 * 5.If configured properly TestCase is PASS.																*
 * 																											*
 * 6.Remaining all cases TestCase is FAIL.																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg extends TestCase {
	
	private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
	WifiAccessPointConfiguration wifiAccessPointConfiguration = null;
	
	TestCaseParam tcp = null;
	
	boolean isValidAccessPointConfiguration = false;
	boolean isSetted = false;
	boolean isPowerModeOn = true;
	
	int powerMode;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		tcp = param;
		
		//configuring WifiDevice to MasterMode
		if(WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode)){
			
			try {
				wifiAccessPointConfiguration = (WifiAccessPointConfiguration) wifiManager.getAccessPointConfiguration();
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.WIFI_GET_AP_COFIGURATION_FAILED){
					System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][init()] Getting Device WifiAccessPointConfiguration is failed ");
					isValidAccessPointConfiguration = false;
				}
			}
		
			if(wifiAccessPointConfiguration != null){
				isValidAccessPointConfiguration = true;				
			}else{
				isValidAccessPointConfiguration = false;
			}
			
		}else{
			isValidAccessPointConfiguration = false;
			System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][init()] Wifi Device is not Support Master Mode");
			
		}	
		
		return isValidAccessPointConfiguration;
	}

	
	
	public void execute() {
		
		//if it is in Power Mode OFF then set to Power Mode OFF
		if(powerMode == WifiManager.WIFI_POWER_MODE_OFF){
			isPowerModeOn = false; 
		}else{
			//setting power mode  "off" for Device
			try {
				wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_OFF);
				isPowerModeOn = false;
				System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] Wifi Device is set Power Mode OFF");
			} catch (IllegalArgumentException e1) {
				setResult(FAIL);
				System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] input Parameter for setPowerMode is invalid ");
			} catch (WifiException e1) {
				if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
					setResult(FAIL);
					System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] Wifi Device Handler is invalid ");
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
					setResult(FAIL);
					System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] Wifi Device Power Same State[WIFI_POWER_MODE_OFF] ");
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
					setResult(FAIL);
					System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] Wifi Device set Power mode failed ");
				}
			}	
		}
		
		//setting WifiAccessPointConfiguration
		try {
			wifiManager.setAccessPointConfiguration(wifiAccessPointConfiguration);
			isSetted = true;
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_SET_AP_COFIGURATION_WITH_POWER_MODE_ON){
				setResult(FAIL);
				System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] Setting Wifi Access Point Configuration with Power Mode On");
			}else if(e.getExceptionID() == WifiException.WIFI_SET_AP_COFIGURATION_FAILED){
				setResult(FAIL);
				System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] Setting Wifi Access Point Configuration Failed");
			}
		} catch(NullPointerException e){
			setResult(FAIL);
			System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] WifiAccessPointConfiguration is null"+wifiAccessPointConfiguration);
		}
		
		if(!isPowerModeOn){
			//setting power mode  "on" for Device
			try {
				wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
				isPowerModeOn = true;
			} catch (IllegalArgumentException e1) {
				setResult(FAIL);
				System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] input Parameter for setPowerMode is invalid "+ e1.getMessage());
			} catch (WifiException e1) {
				if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
					setResult(FAIL);
					System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] Wifi Device Handler is invalid "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
					setResult(FAIL);
					System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] Wifi Device Power Same State[WIFI_POWER_MODE_ON] "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
					setResult(FAIL);
					System.out.println("[WIFIACC_017_WifiMgr_SetWifiAPcfgValidWifiAPcfg][execute()] Wifi Device set Power mode failed "+ e1.getExceptionID()+":"+e1.getMessage());
				}
			}
		}
				
		if(isSetted && isPowerModeOn){
			setResult(PASS);
		}else{
			setResult(FAIL);
		}
	}

	public void unInit() {
	
		wifiAccessPointConfiguration = null;
		wifiManager = null;
		tcp = null;
		
		isSetted = false;
		isValidAccessPointConfiguration = false;
		isPowerModeOn = true;
		
	}
}