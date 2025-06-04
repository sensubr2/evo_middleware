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
 *  File Name           :  WIFIACC_WifiMgr_SetCfgACListMANAGEDMode.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide testing configureAccessControlList method in WifiManager with WifiDevice is configured in MANAGED mode.
 *
 *
 ******************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.wifi.WifiAccessPointConfiguration;
import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;

/* **********************************************************************************************************
 *  																										*
 * 1.Check The Device is supporting Master Mode or not.														*
 * 																											*
 * 2.If it support configure Device in Managed Mode following steps											*
 *   a.power off the device.																				*
 *   b.configure the device in Managed Mode with valid WifiDevice.											*
 *   c.power on the device.																					*
 *   																										*
 * 3.Get AccessControlListType from xml.																	*
 * 																											*
 * 4.Configure Access Control List. 																		*
 * 																											*
 * 5.If WifiException come in configureAccessControlList method in WifiManager TestCase is PASS.			*
 * 																											*
 * 6.Remaining all cases TestCase is FAIL.																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_016_WifiMgr_SetCfgACListMANAGEDMode extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
	WifiAccessPointConfiguration wifiAccessPointConfiguration = null;
	
	TestCaseParam tcp = null;
	
	String accessListTypeString;
	int accessListType; 
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		accessListTypeString = ParameterExtractor.getStringParamValue(tcp, "AccessListType");
		accessListType = WifiACCSuite.convertStringtoInt(accessListTypeString);
		
		tcp = param;
		
		//configuring WifiDevice to MasterMode
		return WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode);
	}
	
	public void execute() {
		
		//configuring AccessControlList 
		try {
			
			wifiManager.configureAccessControlList(accessListType, true);
		
		
		} catch (IllegalArgumentException ie) {
			setResult(FAIL);
			System.out.println("[WIFIACC_016_WifiMgr_SetCfgACListMANAGEDMode][execute()] configure Device request fails provided Access List Type is not valid");
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_ACL_CONFIGUTRATION_FAILED){
			setResult(PASS);
			System.out.println("[WIFIACC_016_WifiMgr_SetCfgACListMANAGEDMode][execute()] configure Device request failed "+ e.getExceptionID()+":"+e.getMessage());
			}
		}
		
		setResult(FAIL);

	}

	public void unInit() {
		
		tcp = null;
		wifiManager = null;
		
	}

}
