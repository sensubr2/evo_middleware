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
 *  File Name           :  WIFIACC_015_WifiMgr_SetCfgACListInvalidListType.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide setting configureAccessControlList method in WifiManager with invalid List type.
 *
 *
 ******************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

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
 *   b.configure the device in Master Mode with valid Wifi Device and domain.								*
 *   c.power on the device.																					*
 *   																										*
 * 3.Get AccessControlListType.																				*
 * 																											*
 * 4.Configure Access Control List. 																		*
 * 																											*
 * 5.If IllegalArgumentException, then TestCase is PASS. Else TestCase is FAIL.								*																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_015_WifiMgr_SetCfgACListInvalidListType extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	
	TestCaseParam tcp = null;
	
	int accessListType; 
	
	int powerMode = 0;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		accessListType = ParameterExtractor.getIntParamValue(tcp, "AccessListType");
		
		tcp = param;
		
		//configuring WifiDevice to MasterMode
		return WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode);
	}
	
	public void execute() {
		
		//configuring AccessControlList 
		try {
			
			wifiManager.configureAccessControlList(accessListType, true);
		} catch (IllegalArgumentException ie) {
			setResult(PASS);
			System.out.println("[WIFIACC_015_WifiMgr_SetCfgACListInvalidListType][execute()] configure Device request fails provided Access List Type is not valid");
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_ACL_CONFIGUTRATION_FAILED){
			setResult(FAIL);
			System.out.println("[WIFIACC_015_WifiMgr_SetCfgACListInvalidListType][execute()] configure Device request failed "+ e.getExceptionID()+":"+e.getMessage());
			}
		}
		
		setResult(FAIL);
		
	}

	public void unInit() {
		
		tcp = null;
		wifiManager = null;

	}

}
