/* **********************************************************************************************************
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
 *  File Name           :  WIFIACC_022_WIFIAccPntCfg_setNameValilidname.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to  the setName method in WifiAccessPointConfiguration with valid name.
 *
 *
 ************************************************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.wifi.WifiAccessPointConfigurationImpl;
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
 * 3.Get WifiAccessPointInfo with WifiManager.																*
 * 																											*
 * 4.Set Device name with setName method in WifiManager 													*
 *  																										*
 * 5.If no Exception,then TestCase is PASS. Else TestCase is FAIL.											*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_022_WIFIAccPntCfg_setNameValilidname extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
	TestCaseParam tcp;
	WifiAccessPointConfigurationImpl wifiAccessPointConfiguration = null;
		
	
	public boolean init(String sequenceId, TestCaseParam param) {

		tcp = param;
					
		//configuring WifiDevice to MasterMode
		return WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode);
	
	}

	
	public void execute() {
	
		//getting WifiAccessPointConfiguration from WifiManager
		try {
			wifiAccessPointConfiguration = (WifiAccessPointConfigurationImpl) wifiManager.getAccessPointConfiguration();
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_GET_AP_COFIGURATION_FAILED){
				setResult(FAIL);
				System.out.println("[WIFI:WIFIACC_012_WIFIAccPntCfg_setNameValilidname][execute()] Getting Wifi Access Point Configuration Failed"+wifiAccessPointConfiguration);
			}
		}
		
				
		//set Name to WifiAccessPointConfiguration
		try {
			wifiAccessPointConfiguration.setName("WifiManager");
			setResult(PASS);
		} catch (NullPointerException e) {
			System.out.println("[WIFI:WIFIACC_012_WIFIAccPntCfg_setNameValilidname][execute()] Wifi Device ssid name is failed ");
			setResult(FAIL);
		}
		
	}

	public void unInit() {
	
	
			
		wifiManager = null;
				
		tcp = null;
		wifiAccessPointConfiguration = null;		
	}

}