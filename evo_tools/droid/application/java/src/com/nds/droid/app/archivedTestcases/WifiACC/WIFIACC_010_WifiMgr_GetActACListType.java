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
 *  File Name           :  WIFIACC_010_WifiMgr_GetActACListType.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to get Active List Type in WifiManager.
 *
 *
 ******************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.wifi.WifiClientInfoList;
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
 * 3.Get AccessControlListType from xml.																	*
 * 																											*
 * 4.Configure Access Control List AccessControlListType. 													*
 * 																											*
 * 5.Get Active Control List Type in WifiManager and Compare if true TestCase is PASS.						*
 * 																											*
 * 6.Remaining all cases TestCase is FAIL.																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_010_WifiMgr_GetActACListType extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
	TestCaseParam tcp;
	WifiClientInfoList wifiClientInfoList = null;
	
	boolean isALCConfirued = false;
	
	String accessListTypeString;
	
	int accessListType = -1;
		
	int activeListType = -1;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {

		tcp = param;
		
		accessListTypeString = ParameterExtractor.getStringParamValue(tcp, "AccessListType");
		accessListType = WifiACCSuite.convertStringtoInt(accessListTypeString);
				
		//configuring WifiDevice to MasterMode
		if(WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode)){
			
			//configuring AccessControlList 
			try {
				
				wifiManager.configureAccessControlList(accessListType, true);
				isALCConfirued = true;
			} catch (IllegalArgumentException ie) {
				isALCConfirued = false;
				System.out.println("[WIFIACC_010_WifiMgr_GetActACListType][init()] configure Device request fails provided Access List Type is not valid");
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.WIFI_ACL_CONFIGUTRATION_FAILED){
					isALCConfirued = false;
				System.out.println("[WIFIACC_010_WifiMgr_GetActACListType][init()] configure Device request failed "+ e.getExceptionID()+":"+e.getMessage());
				}
			}
			
		}else{
			
			isALCConfirued = false;
			System.out.println("[WIFIACC_010_WifiMgr_GetActACListType][init()] configure Device request fails. " );
			
		}
		
		return isALCConfirued;
	
	}
	
	public void execute() {
	
		
		
		//get Active Access Control List Type
		try {
			activeListType = wifiManager.getActiveAccessControlListType();
		} catch (WifiException e) {
			
			if(e.getExceptionID() == WifiException.WIFI_CLIENT_GET_ACTIVE_ACL_TYPE_FAILED){
				setResult(FAIL);
				System.out.println("[WIFIACC_010_WifiMgr_GetActACListType][execute()] get ActiveList Type Failed" );
			}
		}
		
		//compare 
		if(activeListType == accessListType){
			setResult(PASS);
		}else{
			setResult(FAIL);
		}
	}

		
	public void unInit() {
	
		tcp = null;
		wifiManager = null;
		wifiClientInfoList = null;
		
		isALCConfirued = false;
		
		accessListTypeString = null;
			
	}

}
