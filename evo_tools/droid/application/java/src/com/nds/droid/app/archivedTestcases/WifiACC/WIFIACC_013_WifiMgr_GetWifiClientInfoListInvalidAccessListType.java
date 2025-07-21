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
 *  File Name           :  WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to get WifiClientInfoList in WifiManager with invalid Access List Type.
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
 * 																											*
 * 3.Get accessListType from xml																			*
 *   																										*
 * 4.Get WifiClientInfoList using getWifiClientInfoList method in WifiManager with accessListType.			*
 * 					`																						*
 * 5.If IllegalArgumentException, TestCase is PASS. Else TestCase is FAIL.									*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType extends TestCase{

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
	TestCaseParam tcp;
	WifiClientInfoListImpl wifiClientInfoList = null;
	private WifiClientInfo client;
	
	
	
	
	boolean isAccessListEmpty = false;
	boolean isAdded = false;
	
	String accessListTypeString;
	int accessListType;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		tcp = param;
		
		accessListTypeString = ParameterExtractor.getStringParamValue(tcp, "AccessListType");
		accessListType = WifiACCSuite.convertStringtoInt(accessListTypeString);
				
		//configuring WifiDevice to MasterMode
		if(WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode)){
			
			//getting WifiClientInfoList from WifiManager using getWifiClientInfoList method
			try {
				wifiClientInfoList = (WifiClientInfoListImpl) wifiManager.getWifiClientInfoList(accessListType); //WifiClientInfoList.WIFI_CLIENT_INFO_WHITE_LIST
			} catch (WifiException e) {
				System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][init()] Getting ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
			} catch (IllegalArgumentException e) {
				System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][init()] AccessListType is Valid  "+ accessListType);
			}
			
			if(wifiClientInfoList != null){
				
				if(wifiClientInfoList.size() > 0){
					isAccessListEmpty = false;
					System.out.println("[WIFIACC_WifiMgr_GetWifiClientInfoList]  WifiClientInfoList is not empty "+ wifiClientInfoList.size());
				}else{
					isAccessListEmpty = true;
					System.out.println("[WIFIACC_WifiMgr_GetWifiClientInfoList]  WifiClientInfoList is empty "+ wifiClientInfoList.size());
				}
				
			}else {
				 isAccessListEmpty = false;
				 System.out.println("[WIFIACC_WifiMgr_GetWifiClientInfoList]  WifiClientInfoList is not created "+wifiClientInfoList );
			}
			
						
		}else{
			isAccessListEmpty = false;
			System.out.println("[WIFIACC_WifiMgr_GetWifiClientInfoList]  Wifi Device is not Support Master Mode or PowerMode failure.");
		}
		
		if(isAccessListEmpty){
			
			byte[] macAddress = {11,11,11,11,11,11};

			//setting new MacAddres and AccessList
			try {
				client.setMACAddress(macAddress);
			} catch (IllegalArgumentException e) {
				setResult(FAIL);
				macAddress = null;
				System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][init()] MacAddress is invalid  "+macAddress);
			}

			try {
				client.setAccessControlType(accessListType);
			} catch (IllegalArgumentException e) {
				macAddress = null;
				System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][init()] AccessListType is invalid  "+ accessListType);
			}

			//checking Access List size is max(10) or not and then added WifiClientInfo to WifiClientInfoList
			if(wifiClientInfoList.size() < 10){
				
				try {
					isAdded = wifiClientInfoList.add(client);
				} catch (NullPointerException e) {
					isAdded = false;
					System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][init()] client object is null"+ client);
				} catch (ClassCastException ce) {
					isAdded = false;
					System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][init()] ClassCast is invalid");
				}
				
				if(isAdded){
					
					//committed new added WifiClientInfo to WifiClientInfoList
					try {
						wifiClientInfoList.commit();
						isAdded = true;
					} catch (WifiException e) {
						
						if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
							isAdded = false;
							System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][init()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
						}
					}
					
				}else{
					isAdded = false;
					System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][init()] Adding WifiClientInfo into is failed WifiClientInfoList");
				}
				
			}else{
				isAdded = false;
				System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][init()] WifiClientInfoList is Full");
			}
				
		}else{
			isAdded = true;
			System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][init()] Access Control List is not Empty");
		}
		
		return isAdded;
	
	}
	
	public void execute() {
		
		//get WifiClientInfoList
		try {
			wifiClientInfoList = (WifiClientInfoListImpl) wifiManager.getWifiClientInfoList(accessListType);
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_CREATION_FAILED){
				setResult(FAIL);
				System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][execute()] get Wifi Client Info List creation Failed" +e.getExceptionID()+e.getMessage());
			}
		} catch (IllegalArgumentException e) {
			setResult(PASS);
			System.out.println("[WIFIACC_013_WifiMgr_GetWifiClientInfoListInvalidAccessListType][execute()] Access List Type is invalid"+accessListType);
		}
		
		setResult(FAIL);

	}
	
	public void unInit() {
		
		tcp = null;
		
		wifiManager = null;
		wifiClientInfoList = null;
		client = null;
		
		
		isAccessListEmpty = false;
		isAdded = false;
		
		accessListTypeString = null;
		
	}
	
}
