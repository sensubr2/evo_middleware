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
 *  File Name           :  WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide testing invalid setAccessPointConfiguration method in WifiManager with PowerMode On.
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
 * 																											*
 * 4.Get WifiDevice Power Mode. 																			*
 *    																										*
 * 5.If Power Mode is OFF, then setPowerMode to ON.															*
 *   																										*
 * 6.Configure the device using  setAccessPointConfiguration method in WifiManager.							*
 * 																											*
 * 5.If WIFI_SET_AP_COFIGURATION_WITH_POWER_MODE_ON come in  setAccessPointConfiguration method in          *  
 *   WifiManager TestCase is PASS.																			*
 * 																											*
 * 6.Remaining all cases TestCase is FAIL.																	*
 *  																										*
 * 7.If Power Mode is ON, then setPowerMode to OFF.															*
 ************************************************************************************************************/


public class WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON extends TestCase {
	
		private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
		
		WifiAccessPointConfiguration wifiAccessPointConfiguration = null;
		
		TestCaseParam tcp = null;
		
		boolean isValidAccessPointConfiguration = false;
		boolean isPowerModeOn = true;
		
		int powerMode = 0;
		
		public boolean init(String sequenceId, TestCaseParam param) {
			
			tcp = param;
			
			//configuring WifiDevice to MasterMode
			if(WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode)){
				//getting wifiAccessPointConfiguration
				try {
					wifiAccessPointConfiguration = (WifiAccessPointConfiguration) wifiManager.getAccessPointConfiguration();
				} catch (WifiException e) {
					if(e.getExceptionID() == WifiException.WIFI_GET_AP_COFIGURATION_FAILED){
						System.out.println("[WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON][init()] Getting Device WifiAccessPointConfiguration is failed ");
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
				System.out.println("[WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON][init()] Wifi Device is not Support Master Mode");
				
			}
			
			return isValidAccessPointConfiguration;
	}

	
	
	public void execute() {
		
		//getting Power Mode of Device
		try {
			 powerMode = wifiManager.getPowerMode();
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.INVALID_POWER_MODE){
				System.out.println("Invalid Power Mode");
			}
		}
				
		//if it is in Power Mode OFF then set to Power Mode ON
		if(powerMode == WifiManager.WIFI_POWER_MODE_ON){
			isPowerModeOn = true; 
		}else{
			
			//setting power mode  "on" for Device
			try {
				wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
				isPowerModeOn = true;
			} catch (IllegalArgumentException e1) {
				System.out.println("[WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON][init()] input Parameter for setPowerMode is invalid "+ e1.getMessage());
			} catch (WifiException e1) {
				if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
					System.out.println("[WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON][init()] Wifi Device Handler is invalid "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
					System.out.println("[WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON][init()] Wifi Device Power Same State[WIFI_POWER_MODE_ON] "+ e1.getExceptionID()+":"+e1.getMessage());
				}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
					System.out.println("[WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON][init()] Wifi Device set Power mode failed "+ e1.getExceptionID()+":"+e1.getMessage());
				}
			}	
		}
		
		if(isPowerModeOn && wifiAccessPointConfiguration != null){
			
			
			//setting WifiAccessPointConfiguration
			try {
				wifiManager.setAccessPointConfiguration(wifiAccessPointConfiguration);
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.WIFI_SET_AP_COFIGURATION_WITH_POWER_MODE_ON){
					setResult(PASS);
					System.out.println("[WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON][execute()] Setting Wifi Access Point Configuration with Power Mode On");
				}else if(e.getExceptionID() == WifiException.WIFI_SET_AP_COFIGURATION_FAILED){
					setResult(FAIL);
					System.out.println("[WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON][execute()] Setting Wifi Access Point Configuration Failed");
				}
			} catch(NullPointerException e){
				setResult(FAIL);
				System.out.println("[WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON][execute()] WifiAccessPointConfiguration is null"+wifiAccessPointConfiguration);
			}
			
		}else{
			setResult(FAIL);
			System.out.println("[WIFIACC_019_WifiMgr_SetWifiAPcfgValidWifiAPcfgWithPowerModeON] WifiAccessPointConfiguration is not created"+wifiAccessPointConfiguration +"and PowerMode is: "+isPowerModeOn );
		}
		
		setResult(FAIL);
		
	}

	public void unInit() {
	
		wifiManager = null;
		
		wifiAccessPointConfiguration = null;
		tcp = null;
		
		isValidAccessPointConfiguration = false;
		isPowerModeOn = true;
		
	}
}
