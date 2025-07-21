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
 *  File Name           :  WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to get WifiClientInfoList in WifiManager with valid Access List Type.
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
 * 3.Get accessListType from xml																			*
 *   																										*
 * 4.Get WifiClientInfoList using getWifiClientInfoList method in WifiManager with accessListType.			*
 *																											* 				
 * 5.Check getting object is instanceof WifiClientInfoList and not null.		 							*
 * 																											*
 * 6.Print All.																								*																		
 * 																											*
 * 7.If object is instanceof WifiAccessPointConfiguration and not null TestCase is PASS.					*
 * 																											*
 * 8.Remaining all cases TestCase is FAIL.																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
		
	TestCaseParam tcp;
	WifiClientInfoListImpl wifiClientInfoList = null;
	private WifiClientInfo client;
	
	
	
	boolean isALCConfirued = false;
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
				setResult(FAIL);
				System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][init()] Getting ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
			} catch (IllegalArgumentException e) {
				setResult(FAIL);
				System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][init()] AccessListType is Valid  "+ accessListType);
			}
			
			if(wifiClientInfoList != null){
				
				if(wifiClientInfoList.size() > 0){
					isAccessListEmpty = false;
					System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType]  WifiClientInfoList is not empty "+ wifiClientInfoList.size());
				}else{
					isAccessListEmpty = true;
					System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType]  WifiClientInfoList is empty "+ wifiClientInfoList.size());
				}
				
			}else {
				 isAccessListEmpty = false;
				 System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType]  WifiClientInfoList is not created "+wifiClientInfoList );
			}
			
						
		}else{
			isAccessListEmpty = false;
			System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType]  Wifi Device is not Support Master Mode or PowerMode failure. ");
		}
		
		if(isAccessListEmpty){
			
			byte[] macAddress = {11,11,11,11,11,11};

			//setting new MacAddres and AccessList
			try {
				client.setMACAddress(macAddress);
			} catch (IllegalArgumentException e) {
				setResult(FAIL);
				macAddress = null;
				System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][init()] MacAddress is invalid  "+macAddress);
			}

			try {
				client.setAccessControlType(accessListType);
			} catch (IllegalArgumentException e) {
				setResult(FAIL);
				macAddress = null;
				System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][init()] AccessListType is invalid  "+ accessListType);
			}

			//checking Access List size is max(10) or not and then added WifiClientInfo to WifiClientInfoList
			if(wifiClientInfoList.size() < 10){
				
				try {
					isAdded = wifiClientInfoList.add(client);
				} catch (NullPointerException e) {
					isAdded = false;
					System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][init()] client object is null"+ client);
				} catch (ClassCastException ce) {
					isAdded = false;
					System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][init()] ClassCast is invalid");
				}
				
				if(isAdded){
					
					//committed new added WifiClientInfo to WifiClientInfoList
					try {
						wifiClientInfoList.commit();
						isAdded = true;
					} catch (WifiException e) {
						
						if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
							isAdded = false;
							System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][init()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
						}
					}
					
				}else{
					isAdded = false;
					System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][init()] Adding WifiClientInfo into is failed WifiClientInfoList");
				}
				
			}else{
				isAdded = false;
				System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][init()] WifiClientInfoList is Full");
			}
				
		}else{
			isAdded = true;
			System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][init()] Access Control List is not Empty");
		}
		
		return isAdded;
	
	}
	
	public void execute() {
		
		//get WifiClientInfoList
		try {
			wifiClientInfoList = (WifiClientInfoListImpl) wifiManager.getWifiClientInfoList(accessListType);
		} catch (WifiException e) {
			if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_CREATION_FAILED){
				System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][execute()] get Wifi Client Info List creation Failed" +e.getExceptionID()+e.getMessage());
				setResult(FAIL);
			}
		} catch (IllegalArgumentException e) {
			System.out.println("Access List Type is invalid"+accessListType);
		}
		
		if (wifiClientInfoList != null && wifiClientInfoList instanceof WifiClientInfoListImpl) {
			print(wifiClientInfoList);
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		

	}
	
	public void unInit() {
		
		tcp = null;
		
		wifiManager = null;
		wifiClientInfoList = null;
		client = null;
		
		isALCConfirued = false;
		isAccessListEmpty = false;
		isAdded = false;
				
		accessListTypeString = null;
		
	}
	
	public void print(WifiClientInfoListImpl clientlist){
		
		
		if(clientlist != null){
			System.out.println("[WIFIACC_012_WifiMgr_GetWifiClientInfoListValidAccessListType][print()]WifiClientInfoList size: "+clientlist.size());
		}
		
	}

}



