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
 *  File Name           :  WIFIACC_023_WIFIAccPntCfg_setNameInvalidname.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to  the setName method in WifiAccessPointConfiguration with invalid name.
 *
 *
 ************************************************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.wifi.WifiAccessPointConfigurationImpl;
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
 *   b.configure the device in Master Mode with valid WifiDevice and domain.								*
 *   c.power on the device.																					*
 *   																										*
 * 3.get WifiAccessPointInfo with WifiManager.																*
 * 																											*
 * 4.set Device name with setName method in WifiManager. 													*
 *   a.name is getting from xml																				*
 *  																										*
 * 5.if NullPointerException,then TestCase is PASS. Else TestCase is FAIL.									*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_023_WIFIAccPntCfg_setNameInvalidname extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
	TestCaseParam tcp;
	WifiAccessPointConfigurationImpl wifiAccessPointConfiguration = null;
		
	
	String ssidName = null;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		tcp = param;
		
		//getting ssidName from TestCase1.xml
		ssidName = ParameterExtractor.getStringParamValue(tcp, "SSIDName");
			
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
				System.out.println("[WIFI:WIFIACC_012_WIFIAccPntCfg_setNameInvalidname][execute()] Getting Wifi Access Point Configuration Failed"+wifiAccessPointConfiguration);
			}
		}
		
				
		//set Name to WifiAccessPointConfiguration
		try {
			wifiAccessPointConfiguration.setName(ssidName);
		} catch (NullPointerException e) {
			//NullPointerException then this TestCase is Pass
			System.out.println("[WIFI:WIFIACC_012_WIFIAccPntCfg_setNameInvalidname][execute()] Wifi Device ssid name is failed ");
			setResult(PASS);
		}
		
		setResult(FAIL);

	}

	public void unInit() {
	
		ssidName = null;
			
		wifiManager = null;
			
		tcp = null;
		wifiAccessPointConfiguration = null;		
	}

}