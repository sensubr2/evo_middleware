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
 *  File Name           :  WIFIACC_AddDuplicateMacAddress.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide the addition of the duplicate MAC addresses in the Access Control WhiteList and BlackList.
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
 * 4.Check getWifiClientInfoList is empty or not. If empty, added WifiClientInfo to WifiClientInfoList 		*
 * 																											*
 * 5.Create new WifiClientInfo.Set new MACAddress and new AccessList to WifiClientInfo						*
 * 																											*
 * 6.Commit new added WifiClintInfo.																		*
 *  																										*
 * 8.If WIFI_CLIENT_INFO_LIST_COMMIT_FAILED in execute() method TestCase is PASS																				*
 * 																											*
 * 9.Remaining all case TestCase is FAIL																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_007_AddDuplicateMacAddress extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	private WifiClientInfo client = new WifiClientInfo();
	TestCaseParam tcp;
	WifiClientInfoListImpl wifiClientInfoList = null;
	
	boolean isAccessListEmpty = false;
	boolean isAdded = false;
	boolean isDuplicate = true;
	
	String accessListTypeString;
	
	int accessListType;
		
	public boolean init(String sequenceId, TestCaseParam param) {
		
		
		System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] Enter into init()");
		
tcp = param;
		
		accessListTypeString = ParameterExtractor.getStringParamValue(tcp, "AccessListType");
		accessListType = WifiACCSuite.convertStringtoInt(accessListTypeString);
		
		//configuring WifiDevice to MasterMode
		if(WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode)){
			
			//getting WifiClientInfoList from WifiManager using getWifiClientInfoList method
			try {
				wifiClientInfoList = (WifiClientInfoListImpl) wifiManager.getWifiClientInfoList(accessListType); //WifiClientInfoList.WIFI_CLIENT_INFO_WHITE_LIST
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_CREATION_FAILED){
					setResult(FAIL);
					System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] Wifi Client Info Lisr Creation failed");
				}
			} catch (IllegalArgumentException e) {
				setResult(FAIL);
				System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] AccessListType is Valid  "+ accessListType);
			}
			
		   //Checking for WifiClientInfoList is empty or not.If empty add WifiClientInfo to Access List.
			if(wifiClientInfoList.size() > 0){
				isAccessListEmpty = false;
			}else {
				
				//created new client
				byte[] macAddress = {11,11,11,11,11,11};
				
				try {
					client.setMACAddress(macAddress);
				} catch (IllegalArgumentException e) {
					setResult(FAIL);
					macAddress = null;
					System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] MacAddress is invalid  "+macAddress);
				}
				
				try {
					client.setAccessControlType(accessListType);
				} catch (IllegalArgumentException e) {
					setResult(FAIL);
					macAddress = null;
					System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] AccessListType is invalid  "+ accessListType);
				}
				
				//checking Access List size is max(10) or not and then added WifiClientInfo to WifiClientInfoList
				if(wifiClientInfoList.size() < 10){
					
					try {
						isAdded = wifiClientInfoList.add(client);
					} catch (NullPointerException e) {
						isAdded = false;
						System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] client object is null"+ client);
					} catch (ClassCastException ce) {
						isAdded = false;
						System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] ClassCast is invalid");
					}
					
					if(isAdded){
						
						//committed changes
						try {
							wifiClientInfoList.commit();
							isAdded = true;
						} catch (WifiException e) {
							
							if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
								isAdded = false;
								System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
							}
						}
						
					}else{
						isAdded = false;
						System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] Adding WifiClientInfo into is failed WifiClientInfoList");
					}
					
				}else{
					isAdded = false;
					System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] WifiClientInfoList is Full");
				}
				
				if(isAdded){
					isAccessListEmpty = false;
				}else{
					isAccessListEmpty = true;
					System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] Adding WifiCleient to WifiClientInfoList is not sucessfull");
				}
				
			}
			
		}else{
			isAccessListEmpty = true;
			System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] WifiDevice is failed to keep in Master Mode");
		}
		
		System.out.println("[WIFIACC_007_AddDuplicateMacAddress][init()] Exit from init()");
		
		return !isAccessListEmpty;
	}

	
	
	
	public void execute() {
		
		
		System.out.println("[WIFIACC_007_AddDuplicateMacAddress][execute()] Enter into execute()");
		
		//created new client
		byte[] macAddress = {11,11,11,11,11,11};
		
		try {
			client.setMACAddress(macAddress);
		} catch (IllegalArgumentException e) {
			setResult(FAIL);
			macAddress = null;
			System.out.println("[WIFIACC_007_AddDuplicateMacAddress][execute()] MacAddress is invalid  "+macAddress);
		}
		
		try {
			client.setAccessControlType(accessListType);
		} catch (IllegalArgumentException e) {
			setResult(FAIL);
			macAddress = null;
			System.out.println("[WIFIACC_007_AddDuplicateMacAddress][execute()] AccessListType is invalid  "+ accessListType);
		}
		
		//checking Access List size is max(10) or not and then added WifiClientInfo to WifiClientInfoList
		if(wifiClientInfoList.size() < 10){
			
			try {
				isAdded = wifiClientInfoList.add(client);
			} catch (NullPointerException e) {
				isAdded = false;
				System.out.println("[WIFIACC_007_AddDuplicateMacAddress][execute()] client object is null"+ client);
			} catch (ClassCastException ce) {
				isAdded = false;
				System.out.println("[WIFIACC_007_AddDuplicateMacAddress][execute()] ClassCast is invalid");
			}
			
			if(isAdded){
				
				//committed changes
				try {
					wifiClientInfoList.commit();
					setResult(FAIL);
				} catch (WifiException e) {
					
					if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
						setResult(PASS);
						System.out.println("[WIFIACC_007_AddDuplicateMacAddress][execute()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
					}
				}
				
			}else{
				setResult(FAIL);
				System.out.println("[WIFIACC_007_AddDuplicateMacAddress][execute()] Adding WifiClientInfo into is failed WifiClientInfoList");
			}
			
		}else{
			setResult(FAIL);
			System.out.println("[WIFIACC_007_AddDuplicateMacAddress][execute()] WifiClientInfoList is Full");
		}
		
		setResult(FAIL);
		
		System.out.println("[WIFIACC_007_AddDuplicateMacAddress][execute()] Exit from execute()");
		
	}



	public void unInit() {

		System.out.println("[WIFIACC_007_AddDuplicateMacAddress][unInit()] Enter into unInit()");
		
		client = null;
		tcp = null;
		wifiManager = null;
		wifiClientInfoList = null;

		isAccessListEmpty = false;
		isAdded = false;
		isDuplicate = false;
		
		System.out.println("[WIFIACC_007_AddDuplicateMacAddress][unInit()] Exit into unInit()");
		
		
		
	}

}