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
 *  File Name           :  WIFIACC_DisplayAssosiateList.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide the Display AssosiateList of WifiDevice.
 *
 *
 ******************************************************************************/
package com.nds.droid.app.testcases.WifiACC;

import com.nds.core.wifi.WifiAccessPointConfigurationImpl;
import com.nds.core.wifi.WifiClientInfo;
import com.nds.core.wifi.WifiClientInfoListImpl;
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
 * 3.Get Associated WifiClientInfoList with WifiManager.													*
 * 					`																						*
 * 4.PrintAll WifiClientInfo.																		 		*
 *  																										*
 * 5.TestCase is PASS if List empty or not empty.															*
 * 																											*
 * 6.Remaining all case TestCase is FAIL.																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_005_DisplayAssosiateList extends TestCase {

	
	private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
	TestCaseParam tcp;
	WifiClientInfoListImpl wifiClientInfoList = null;
	WifiAccessPointConfigurationImpl wifiAccessPointConfiguration = null;
		
	boolean hasList = true;
		
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		System.out.println("[WIFIACC_005_DisplayAssosiateList][init()] Enter into init()");
		
		tcp = param;
		
		
		
		System.out.println("[WIFIACC_005_DisplayAssosiateList][init()] Exit from init()");
		
		//configuring WifiDevice to MasterMode
		return WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode);
		
	}

	
	
	
	public void execute() {
		
		System.out.println("[WIFIACC_005_DisplayAssosiateList][execute()] Enter into execute()");
		
		//getting WifiClientInfoList from WifiManager using getWifiClientInfoList method
		try {
			wifiClientInfoList = (WifiClientInfoListImpl) wifiManager.getWifiClientInfoList(WifiClientInfoListImpl.WIFI_CLIENT_INFO_ASSOCIATION_LIST);
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_CREATION_FAILED){
			setResult(FAIL);
			System.out.println("[WIFIACC_005_DisplayAssosiateList][execute()] Wifi Client Info Lisr Creation failed");
			}
		} catch (IllegalArgumentException e) {
			setResult(FAIL);
			System.out.println("[WIFIACC_005_DisplayAssosiateList][execute()] AccessListType is Valid  ");
		}
		
		if(wifiClientInfoList != null ){
			if(wifiClientInfoList.size() > 0){
				//Print all information of Clients 
				hasList = printAll(wifiClientInfoList);
				 
			}else{
				hasList = true;
				System.out.println("[WIFIACC_005_DisplayAssosiateList][execute()] No Associate WifiClient List "+wifiClientInfoList.size());
			}
			
			
		}else{
			hasList = false;
			System.out.println("[WIFIACC_005_DisplayAssosiateList][execute()] getting Associate WifiClient List failed"+wifiClientInfoList);
		}
		
		if(hasList){
			setResult(PASS);
		}else{
			setResult(FAIL);
		}
		
		System.out.println("[WIFIACC_005_DisplayAssosiateList][execute()] Exit from execute()");
		
		
	}



	public void unInit() {
		
		System.out.println("[WIFIACC_005_DisplayAssosiateList][unInit()] Enter into unInit()");
		
		wifiManager = null;
		tcp = null;
		wifiClientInfoList = null;
		wifiAccessPointConfiguration = null;
				
		hasList = true;
		
		System.out.println("[WIFIACC_005_DisplayAssosiateList][unInit()] Exit into unInit()");
		
		
				
	}
	
	public boolean printAll(WifiClientInfoListImpl list){
		
		System.out.println("[WIFIACC_005_DisplayAssosiateList][printAll()] Enter into printAll()");
		
		WifiClientInfo wifiClientInfo;
		
		for(int index = 0; index < list.size(); index++){
			wifiClientInfo = (WifiClientInfo) wifiClientInfoList.get(index);
			System.out.println("[WIFIACC_005_DisplayAssosiateList][printAll()]Mac Address: "+wifiClientInfo.getMACAddress());
			System.out.println("[WIFIACC_005_DisplayAssosiateList][printAll()]Access Control Type"+wifiClientInfo.getAccessControlType());
		}
		
		System.out.println("[WIFIACC_005_DisplayAssosiateList][printAll()] Exit into printAll()");
			
		return true;
	}

}
