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
 *  File Name           :  WIFIACC_EditingMacAddress.java
 *  Author              :  Chandrababu K
 *  Originated          :
 *  Description         :  This testcase to provide the Editing of the MAC addresses in the Access Control WhiteList.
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
 * 5.Get WifiClientInfo from WifiClientInfoList for deletion												*
 * 																											*
 * 6.Delete WifiClientInfo from WifiClientInfoList															*
 *  																										*
 * 7.Commit Changes.																						*
 *  																										*
 * 8.If committed properly PASS																				*
 * 																											*
 * 9.Remaining all case TestCase is FAIL																	*
 *  																										*
 ************************************************************************************************************/
public class WIFIACC_003_DeletingMacAddress extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	private WifiClientInfo client;
	TestCaseParam tcp;
	WifiClientInfoListImpl wifiClientInfoList = null;
	boolean isAccessListEmpty = true;
	boolean isAdded = false;
	boolean isDeleted = false;

	String accessListTypeString;
	
	int accessListType;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		System.out.println("[WIFIACC_003_DeletingMacAddress][init()] Enter into init()");
		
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
					System.out.println("[WIFIACC_003_DeletingMacAddress][init()] Wifi Client Info Lisr Creation failed");
				}
			} catch (IllegalArgumentException e) {
				setResult(FAIL);
				System.out.println("[WIFIACC_003_DeletingMacAddress][init()] AccessListType is Valid  "+ accessListType);
			}
			
		   //Checking for WifiClientInfoList is empty or not.If empty add WifiClientInfo to Access List.
			if(wifiClientInfoList.size() > 0){
				isAccessListEmpty = false;
			}else {
				//created new client
				client = new WifiClientInfo();
				
				byte[] macAddress = {11,11,11,11,11,11};
				
				try {
					client.setMACAddress(macAddress);
				} catch (IllegalArgumentException e) {
					setResult(FAIL);
					macAddress = null;
					System.out.println("[WIFIACC_003_DeletingMacAddress][init()] MacAddress is invalid  "+macAddress);
				}
				
				try {
					client.setAccessControlType(accessListType);
				} catch (IllegalArgumentException e) {
					setResult(FAIL);
					macAddress = null;
					System.out.println("[WIFIACC_003_DeletingMacAddress][init()] AccessListType is invalid  "+ accessListType);
				}
				
				//checking Access List size is max(10) or not and then added WifiClientInfo to WifiClientInfoList
				if(wifiClientInfoList.size() < 10){
					
					try {
						isAdded = wifiClientInfoList.add(client);
					} catch (NullPointerException e) {
						isAdded = false;
						System.out.println("[WIFIACC_003_DeletingMacAddress][init()] client object is null"+ client);
					} catch (ClassCastException ce) {
						isAdded = false;
						System.out.println("[WIFIACC_003_DeletingMacAddress][init()] ClassCast is invalid");
					}
					
					if(isAdded){
						
						//Committed changes
						try {
							wifiClientInfoList.commit();
							isAdded = true;
						} catch (WifiException e) {
							
							if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
								isAdded = false;
								System.out.println("[WIFIACC_003_DeletingMacAddress][init()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
							}
						}
						
					}else{
						isAdded = false;
						System.out.println("[WIFIACC_003_DeletingMacAddress][init()] Adding WifiClientInfo into is failed WifiClientInfoList");
					}
					
				}else{
					isAdded = false;
					System.out.println("[WIFIACC_003_DeletingMacAddress][init()] WifiClientInfoList is Full");
				}
				
				if(isAdded){
					isAccessListEmpty = false;
				}else{
					isAccessListEmpty = true;
					System.out.println("[WIFIACC_003_DeletingMacAddress][init()] Adding WifiCleient to WifiClientInfoList is not sucessfull");
				}
				
			}
			
		}else{
			isAccessListEmpty = true;
			System.out.println("[WIFIACC_003_DeletingMacAddress][init()] WifiDevice is failed to keep in Master Mode");
		}
		
		System.out.println("[WIFIACC_003_DeletingMacAddress][init()] Exit from init()");
		
		return !isAccessListEmpty;
		
		
	
	}
	
	
	public void execute() {
		
		System.out.println("[WIFIACC_003_DeletingMacAddress][execute()] Enter into execute()");
		
		//getting WifiClientInfo from WifiClientInfoList for deleting
		client = (WifiClientInfo)wifiClientInfoList.get(0);
		
		if(client != null){
			
			if(client.getAccessControlType() ==  accessListType){ 
				
				//delete from WifiClientInfoList
				try {
					isDeleted = wifiClientInfoList.remove(client);
				} catch (NullPointerException e) {
					isDeleted = false;
					System.out.println("[WIFIACC_003_DeletingMacAddress][execute()] client object is null"+ client);
				} catch (ClassCastException ce) {
					isDeleted = false;
					System.out.println("[WIFIACC_003_DeletingMacAddress][execute()] ClassCast is invalid");
				}
				
				if(isDeleted){
					
					//Committed changes
					try {
						wifiClientInfoList.commit();
						isDeleted = true;
					} catch (WifiException e) {
						
						if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
							isDeleted = false;
							System.out.println("[WIFIACC_003_DeletingMacAddress][execute()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
						}
					}
				}else{
					System.out.println("[WIFIACC_003_DeletingMacAddress][execute()] WifiClientInfo deletion is fail"+isDeleted);
					isDeleted = false;
				}
				
			}else{
				
				isDeleted = false;
				System.out.println("[WIFIACC_003_DeletingMacAddress][execute()] AccessList Type is not matching");
			}
			
		}else{
			isDeleted = false;
			System.out.println("[WIFIACC_003_DeletingMacAddress][execute()] WifiClientInfo is null "+client);
		}
	
		//changes are done properly then testcase is PASS
		if(isDeleted){
			setResult(PASS);
		}else{
			setResult(FAIL);
		}
		
		System.out.println("[WIFIACC_003_DeletingMacAddress][execute()] Exit from execute()");
		
	    	

	}

	
	
	public void unInit() {
	
		
		System.out.println("[WIFIACC_003_DeletingMacAddress][unInit()] Enter into unInit()");
		
		tcp = null;
		wifiManager = null;
		wifiClientInfoList = null;
		client = null;
		
		isAdded = false;
		isAccessListEmpty = true;
		isDeleted = false;
		
		accessListTypeString = null;
		
		System.out.println("[WIFIACC_003_DeletingMacAddress][unInit()] Exit into unInit()");

	}
 	

}
