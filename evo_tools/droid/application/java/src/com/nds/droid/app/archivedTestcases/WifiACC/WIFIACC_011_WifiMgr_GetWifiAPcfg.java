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
 *  File Name           :  WIFIACC_011_WifiMgr_GetWifiAPcfg.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide testing valid getAccessPointConfiguration method in WifiManager .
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
 * 4.Check getting object is instanceof WifiAccessPointConfiguration and not null 							*
 * 																											*
 * 5.Print All .																							*																		
 * 																											*
 * 6.If object is instanceof WifiAccessPointConfiguration and not null TestCase is PASS.					*
 * 																											*
 * 7.Remaining all cases TestCase is FAIL.																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_011_WifiMgr_GetWifiAPcfg extends TestCase {

	
	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	
	
	WifiAccessPointConfiguration wifiAccessPointConfiguration = null;
	
	TestCaseParam tcp = null;
		
	public boolean init(String sequenceId, TestCaseParam param) {
		
		tcp = param;
		//configuring WifiDevice to MasterMode	
		return WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode);
	}

	
	
	public void execute() {
		//getting wifiAccessPointConfiguration
		try {
			wifiAccessPointConfiguration = (WifiAccessPointConfiguration) wifiManager.getAccessPointConfiguration();
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_GET_AP_COFIGURATION_FAILED){
				System.out.println("[WIFIACC_011_WifiMgr_GetWifiAPcfg][execute()] Getting Device WifiAccessPointConfiguration is failed ");
				setResult(FAIL);
			}
		}
	
		if(wifiAccessPointConfiguration != null && wifiAccessPointConfiguration instanceof WifiAccessPointConfiguration){
			setResult(PASS);			
			printWifiAccessPointConfigurationInfo(wifiAccessPointConfiguration);
		}else{
			setResult(FAIL);
			System.out.println("[WIFIACC_011_WifiMgr_GetWifiAPcfg][execute()] WifiAccessPointConfiguration is null or wifiAccessPointConfiguration is not instanceof  WifiAccessPointConfiguration"+wifiAccessPointConfiguration);
		}
	}

	public void unInit() {
	
		wifiAccessPointConfiguration = null;
		tcp = null;
		wifiManager = null;
		

	}
	
	public void printWifiAccessPointConfigurationInfo(WifiAccessPointConfiguration wifiAPCfg){
		System.out.println("[WIFIACC_011_WifiMgr_GetWifiAPcfg][printWifiAccessPointConfigurationInfo()]WifiAccessPointConfigurationInformation :");
		System.out.println("[WIFIACC_011_WifiMgr_GetWifiAPcfg][printWifiAccessPointConfigurationInfo()]WifiAccessPoint Name : "+wifiAPCfg.getName());
		System.out.println("[WIFIACC_011_WifiMgr_GetWifiAPcfg][printWifiAccessPointConfigurationInfo()]WifiAccessPoint EncryptionKey : "+wifiAPCfg.getEncryptionKey());
		System.out.println("[WIFIACC_011_WifiMgr_GetWifiAPcfg][printWifiAccessPointConfigurationInfo()]WifiAccessPoint Standard Type : "+wifiAPCfg.getStandard());
		System.out.println("[WIFIACC_011_WifiMgr_GetWifiAPcfg][printWifiAccessPointConfigurationInfo()]WifiAccessPoint Channel : "+wifiAPCfg.getChannel());
		System.out.println("[WIFIACC_011_WifiMgr_GetWifiAPcfg][printWifiAccessPointConfigurationInfo()]WifiAccessPoint WEP Authentication Algorithm : "+wifiAPCfg.getWEPAuthAlgo());
		System.out.println("[WIFIACC_011_WifiMgr_GetWifiAPcfg][printWifiAccessPointConfigurationInfo()]WifiAccessPoint Supported Encryption Type : "+wifiAPCfg.getSupportedEncryptionInfo());
		System.out.println("[WIFIACC_011_WifiMgr_GetWifiAPcfg][printWifiAccessPointConfigurationInfo()]WifiAccessPoint WPSConfiguration : "+wifiAPCfg.getWPSConfiguration());
	}
}