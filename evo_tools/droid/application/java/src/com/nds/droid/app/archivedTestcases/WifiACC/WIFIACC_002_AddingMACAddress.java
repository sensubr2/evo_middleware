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
 *  File Name           :  WIFIACC_AddingMACAddress.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide the addition of the MAC addresses in the Access Control WhiteList/BlackList.
 *
 *
 ******************************************************************************/
package com.nds.droid.app.testcases.WifiACC;


import com.nds.core.wifi.WifiClientInfo;
import com.nds.core.wifi.WifiClientInfoListImpl;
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
 * 3.Get WifiClientInfoList with WifiManager.																*
 * 					`																						*
 * 4.Create new WifiClientInfo.Set new MACAddress and new AccessList to WifiClientInfo				  		*
 * 																											*
 * 5.Commit new added WifiClintInfo.																		*																		
 * 																											*
 * 6.If committed properly PASS																				*
 * 																											*
 * 7.Remaining all case TestCase is FAIL																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_002_AddingMACAddress extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	
	TestCaseParam tcp;
	WifiClientInfoListImpl wifiClientInfoList = null;
	WifiClientInfo client = null;
	
	boolean isAdded = false;


	String accessListTypeString;
	
	int accessListType;
	int powerMode = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		System.out.println("[WIFIACC_002_AddingMACAddress][init()] Enter into init()");
		
		tcp = param;
		
		accessListTypeString = ParameterExtractor.getStringParamValue(tcp, "AccessListType");
		accessListType = WifiACCSuite.convertStringtoInt(accessListTypeString);
			
		System.out.println("[WIFIACC_002_AddingMACAddress][init()] Exit from init()");
		
		//configuring WifiDevice to MasterMode
		return WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode);
		
	
	}
	
	
	public void execute() {
	
		System.out.println("[WIFIACC_002_AddingMACAddress][execute()] Enter into execute()");
		
		//getting WifiClientInfoList from WifiManager using getWifiClientInfoList method
		try {
			wifiClientInfoList = (WifiClientInfoListImpl) wifiManager.getWifiClientInfoList(accessListType); //WifiClientInfoList.WIFI_CLIENT_INFO_WHITE_LIST
		} catch (WifiException e) {
			setResult(FAIL);
			System.out.println("[WIFIACC_002_AddingMACAddress][execute()] Getting ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
		} catch (IllegalArgumentException e) {
			setResult(FAIL);
			System.out.println("[WIFIACC_002_AddingMACAddress][execute()] AccessListType is Valid  "+ accessListType);
		}
		
		//create new WifiClientInfo
		client = new WifiClientInfo();
		
		byte[] macAddress = {11,11,11,11,11,11};
		
		//setting new MacAddres and AccessList
		try {
			client.setMACAddress(macAddress);
		} catch (IllegalArgumentException e) {
			setResult(FAIL);
			macAddress = null;
			System.out.println("[WIFIACC_002_AddingMACAddress][execute()] MacAddress is invalid  "+macAddress);
		}
		
		try {
			client.setAccessControlType(accessListType);
		} catch (IllegalArgumentException e) {
			setResult(FAIL);
			macAddress = null;
			System.out.println("[WIFIACC_002_AddingMACAddress][execute()] AccessListType is invalid  "+ accessListType);
		}
		
		//checking Access List size is max(10) or not and then added WifiClientInfo to WifiClientInfoList
		if(wifiClientInfoList.size() < 10){
			
			try {
				isAdded = wifiClientInfoList.add(client);
			} catch (NullPointerException e) {
				isAdded = false;
				System.out.println("[WIFIACC_002_AddingMACAddress][execute()] client object is null"+ client);
			} catch (ClassCastException ce) {
				isAdded = false;
				System.out.println("[WIFIACC_002_AddingMACAddress][execute()] ClassCast is invalid");
			}
			
			if(isAdded){
				
				//committed new added WifiClientInfo to WifiClientInfoList
				try {
					wifiClientInfoList.commit();
					isAdded = true;
				} catch (WifiException e) {
					
					if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
						isAdded = false;
						System.out.println("[WIFIACC_002_AddingMACAddress][execute()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
					}
				}
				
			}else{
				isAdded = false;
				System.out.println("[WIFIACC_002_AddingMACAddress][execute()] Adding WifiClientInfo into is failed WifiClientInfoList");
			}
			
		}else{
			isAdded = false;
			System.out.println("[WIFIACC_002_AddingMACAddress][execute()] WifiClientInfoList is Full");
		}

		//commit is done properly then testcase is PASS
		if(isAdded){
			setResult(PASS);
		}else{
			setResult(FAIL);
		}
		
		System.out.println("[WIFIACC_002_AddingMACAddress][execute()] Exit from execute()");
		
		

	}

	
	
	public void unInit() {
	
		
		System.out.println("[WIFIACC_002_AddingMACAddress][unInit()] Enter into unInit()");
		
		tcp = null;
		wifiManager = null;
		wifiClientInfoList = null;
		client = null;
				
		isAdded = false;
						
		accessListTypeString = null;;
		
		System.out.println("[WIFIACC_002_AddingMACAddress][unInit()] Exit into unInit()");
		
		
 	}

}
