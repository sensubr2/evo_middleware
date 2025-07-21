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
 *  File Name           :  WIFIACC_CheckMaxEntriesToAccessList.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide the addition of the MAC addresses in the Access Control WhiteList upto max size.
 *
 *
 ************************************************************************************************************/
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
 * 																											*
 * 4.Check getWifiClientInfoList is empty or not. If empty, added Max WifiClientInfo to WifiClientInfoList 	*
 * 																											*
 * 5.Create new 11th WifiClientInfo																			*
 * 																											*
 * 6.Set new MACAddress WifiClientInfo 																		*
 *  																										*
 * 7.Commit Changes.																						*
 * 																											*
 * 8.If committed fail, TestCase is PASS																	*
 * 																											*
 * 9.Remaining all case TestCase is FAIL																	*
 *  																										*
 ************************************************************************************************************/

public class WIFIACC_006_CheckMaxEntriesToAccessList extends TestCase {

	TestCaseParam tcp;
	
	WifiManager wifiManager = WifiACCSuite.wifiManager;
	WifiClientInfo client;
	WifiClientInfoListImpl wifiClientInfoList = null;
	
	boolean isAccessListEmpty = false;
	boolean isAdded = false;
	boolean isMax = false;

	String accessListTypeString;
	
	int accessListType;

	
	public boolean init(String sequenceId, TestCaseParam param) {

		
		System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] Enter into init()");
		
		accessListTypeString = ParameterExtractor.getStringParamValue(tcp, "AccessListType");
		accessListType = WifiACCSuite.convertStringtoInt(accessListTypeString);
		
		//configuring WifiDevice to MasterMode
		if(WifiACCSuite.configureWifiDevicetoMasterMode(WifiACCSuite.isMasterMode)){
			
			//getting WifiClientInfoList from WifiManager using getWifiClientInfoList method
			try {
				wifiClientInfoList = (WifiClientInfoListImpl) wifiManager.getWifiClientInfoList(accessListType); //WifiClientInfoList.WIFI_CLIENT_INFO_WHITE_LIST
			} catch (WifiException e) {
				System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] Getting ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
			} catch (IllegalArgumentException e) {
				System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] AccessListType is Valid  "+ accessListType);
			}
			
			//checking for WifiClientInfoList is empty or not.If empty add WifiClientInfo to Access List.
			if(wifiClientInfoList != null){
				
				if(wifiClientInfoList.size() > 0){
					
					if(wifiClientInfoList.removeAll()){
						isAccessListEmpty = true;
					}else{
					    isAccessListEmpty = false;
					    System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] Removing from ClientInfoList is failed");
					}
					
				}else {
					isAccessListEmpty = true;
					System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] wifiClientInfoList is empty"+wifiClientInfoList.size());
				}
				
			}else{
				isAccessListEmpty = false;
				System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] wifiClientInfoList is null"+wifiClientInfoList);
			}
			
			//Adding 10 client to AccessList
			if(isAccessListEmpty){
				
				for(int index = 0; index < 10; index++){
					
					byte[] macAddress = {(byte) (10+index),(byte) (10+index),(byte) (10+index),(byte) (10+index),(byte) (10+index),(byte) (10+index)};
					
					//setting new MacAddres and AccessList
					try {
						client.setMACAddress(macAddress);
					} catch (IllegalArgumentException e) {
						isAdded = false;
						macAddress = null;
						System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] MacAddress is invalid  "+macAddress);
					}
					
					try {
						client.setAccessControlType(accessListType);
					} catch (IllegalArgumentException e) {
						isAdded = false;
						macAddress = null;
						System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] AccessListType is invalid  "+ accessListType);
					}
					
					if(wifiClientInfoList.size() <= 10){
						
						try {
							isAdded = wifiClientInfoList.add(client);
						} catch (NullPointerException e) {
							isAdded = false;
							System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] client object is null"+ client);
						} catch (ClassCastException ce) {
							isAdded = false;
							System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] ClassCast is invalid");
						}
											
					}else{
						isAdded = false;
						System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] WifiClientInfoList is Full");
					}
					
				}
				
			}else{
				isAdded = false;
				System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] wifiClientInfoList is not Empty");
			}
			
			if(isAdded){
				
				//committed new added WifiClientInfo to WifiClientInfoList
				try {
					wifiClientInfoList.commit();
					isAdded = true;
				} catch (WifiException e) {
					
					if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
						isAdded = false;
						System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
					}
				}
				
			}else{
				isAdded = false;
				System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] Adding WifiClientInfo into is failed WifiClientInfoList");
			}
			
		}else{
			isAdded = false;
			System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] WifiDevice is failed to keep in Master Mode");
		}
		
		System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][init()] Exit from init()");
		
		return isAdded;
		
	}
	
	public void execute() {
		
		System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][execute()] Enter into execute()");
		
		//11th element is adding
		
		byte[] macAddress11 = {33,33,33,33,33,33};
		//setting new MacAddres and AccessList
		try {
			client.setMACAddress(macAddress11);
		} catch (IllegalArgumentException e) {
			isAdded = false;
			macAddress11 = null;
			System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][execute()] MacAddress is invalid  "+macAddress11);
		}
		
		try {
			client.setAccessControlType(accessListType);
		} catch (IllegalArgumentException e) {
			isAdded = false;
			macAddress11 = null;
			System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][execute()] AccessListType is invalid  "+ accessListType);
		}
		
		try {
			isAdded = wifiClientInfoList.add(client);
		} catch (NullPointerException e) {
			isAdded = false;
			System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][execute()] client object is null"+ client);
		} catch (ClassCastException ce) {
			isAdded = false;
			System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][execute()] ClassCast is invalid");
		}
		
		if(isAdded){
			
			//committed new added WifiClientInfo to WifiClientInfoList
			try {
				wifiClientInfoList.commit();
				isMax = false;
			} catch (WifiException e) {
				
				if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
					isMax = true;
					System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][execute()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
				}
			}
			
		}else{
			isMax = false;
			System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][execute()] Adding WifiClientInfo into is failed WifiClientInfoList");
		}
	
		if (isMax) {
			setResult(PASS);					
		}else{
			setResult(FAIL);					
		}
		
		System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][execute()] Exit from execute()");
		
		

	}



	public void unInit() {

		System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][unInit()] Enter into unInit()");
		
		tcp = null;
		
		wifiManager = null;
		client = null;
		wifiClientInfoList = null;

		
		
		isAccessListEmpty = false;
		isAdded = false;
		isMax = false;
		
		System.out.println("[WIFIACC_006_CheckMaxEntriesToAccessList][unInit()] Exit into unInit()");
		
		
	}

}
