/* **********************************************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************************************
 *
 *  Project Name        :  WiFi 
 *  Task/Module Name    :  Proj.com.nds.droid.app.testcases.Wifi
 *  File Name           :  WIFIACC_021_WifiAccPntCfg_SetStandard_Invalid_standardType.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide the setStandrd method in WifiAccessPointConfiguration with invalid standard type.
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
 * 2.If it support configure Device in Master Mode following steps											*
 *   a.power off the device.																				*
 *   b.configure the device in Master Mode with valid WifiDevice and domain.								*
 *   c.power on the device.																					*
 *   																										*
 * 3.Get WifiAccessPointConfiguration with WifiManager.														*
 * 																											*
 * 4.Set standardType using setStandardType with WifiAccessPonintConfiguration.								*
 * 																											*
 * 5.If IllegalArgumentException, then TestCase is PASS.													*
 *   																										*
 * 6.Remaining Cases FAIL.					 																*
 * 																											*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_021_WifiAccPntCfg_SetStandard_Invalid_standardType extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
	TestCaseParam tcp;
	WifiAccessPointConfigurationImpl wifiAccessPointConfiguration = null;
	
		
	int standardType;
	
		
	public boolean init(String sequenceId, TestCaseParam param) {

		tcp = param;
		
		standardType = ParameterExtractor.getIntParamValue(tcp, "StandardType");
		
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
				System.out.println("[WIFIACC_021_WifiAccPntCfg_SetStandard_Invalid_standardType][execute()] Getting Wifi Access Point Configuration Failed"+wifiAccessPointConfiguration);
			}
		}
		
		
		//setting new StandardType
		try {
		    wifiAccessPointConfiguration.setStandard(standardType);
		} catch (IllegalArgumentException e) {
			setResult(PASS);
			System.out.println("[WIFIACC_021_WifiAccPntCfg_SetStandard_Invalid_standardType][execute()] Setting Wifi Access Point Configuration with Standard Type is Failed"+standardType);
		}
		
		setResult(FAIL);

	}

	
	public void unInit() {
	
		tcp = null;
		wifiManager = null;
		wifiAccessPointConfiguration = null;
		
	}

}
