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
 * 5.Get WifiClientInfo from WifiClientInfoList for editing													*
 * 																											*
 * 6.Set new MACAddress WifiClientInfo 																		*
 *  																										*
 * 7.Commit Changes.
 * 																											*
 * 8.If committed properly PASS																				*
 * 																											*
 * 9.Remaining all case TestCase is FAIL																	*
 *  																										*
 ************************************************************************************************************/
public class WIFIACC_004_EditingMacAddress extends TestCase {

	private WifiManager wifiManager = WifiACCSuite.wifiManager;
	private WifiClientInfo client;
	TestCaseParam tcp;
	WifiClientInfoListImpl wifiClientInfoList = null;
	
	boolean isAccessListEmpty = true;
	boolean isAdded = false;
	boolean isUpdated = false;
	
	String accessListTypeString;
	
	int accessListType;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		System.out.println("[WIFIACC_004_EditingMacAddress][init()] Enter into init()");
		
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
				System.out.println("[WIFIACC_004_EditingMacAddress][init()] Getting ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
			} catch (IllegalArgumentException e) {
				setResult(FAIL);
				System.out.println("[WIFIACC_004_EditingMacAddress][init()] AccessListType is Valid  "+ accessListType);
			}
			
		   //checking for WifiClientInfoList is empty or not.If empty add WifiClientInfo to Access List.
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
					System.out.println("[WIFIACC_004_EditingMacAddress][init()] MacAddress is invalid  "+macAddress);
				}
				
				try {
					client.setAccessControlType(accessListType);
				} catch (IllegalArgumentException e) {
					setResult(FAIL);
					macAddress = null;
					System.out.println("[WIFIACC_004_EditingMacAddress][init()] AccessListType is invalid  "+ accessListType);
				}
				
				//checking Access List size is max(10) or not and then added WifiClientInfo to WifiClientInfoList
				if(wifiClientInfoList.size() < 10){
					
					try {
						isAdded = wifiClientInfoList.add(client);
					} catch (NullPointerException e) {
						isAdded = false;
						System.out.println("[WIFIACC_004_EditingMacAddress][init()] client object is null"+ client);
					} catch (ClassCastException ce) {
						isAdded = false;
						System.out.println("[WIFIACC_004_EditingMacAddress][init()] ClassCast is invalid");
					}
					
					if(isAdded){
						
						//committed changes
						try {
							wifiClientInfoList.commit();
							isAdded = true;
						} catch (WifiException e) {
							
							if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
								isAdded = false;
								System.out.println("[WIFIACC_004_EditingMacAddress][init()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
							}
						}
						
					}else{
						isAdded = false;
						System.out.println("[WIFIACC_004_EditingMacAddress][init()] Adding WifiClientInfo into is failed WifiClientInfoList");
					}
					
				}else{
					isAdded = false;
					System.out.println("[WIFIACC_004_EditingMacAddress][init()] WifiClientInfoList is Full");
				}
				
				if(isAdded){
					isAccessListEmpty = false;
				}else{
					isAccessListEmpty = true;
					System.out.println("[WIFIACC_004_EditingMacAddress][init()] Adding WifiCleient to WifiClientInfoList is not sucessfull");
				}
				
			}
			
		}else{
			isAccessListEmpty = true;
			System.out.println("[WIFIACC_004_EditingMacAddress][init()] WifiDevice is failed to keep in Master Mode");
		}
		
		System.out.println("[WIFIACC_004_EditingMacAddress][init()] Exit from init()");
				
		return !isAccessListEmpty;
		
		
	
	}
	
	
	public void execute() {
		
		System.out.println("[WIFIACC_004_EditingMacAddress][execute()] Enter into execute()");
		
		isAdded = false;
    	byte[] macAddress1 = {22,22,22,22,22,22};
    	
    	//getting WifiClientInfo from WifiClientInfoList for editing
		client = (WifiClientInfo)wifiClientInfoList.get(0);
		
		if(client != null){
			
			if(client.getAccessControlType() ==  accessListType){ //WifiClientInfo.ACCESS_CONTROL_IN_WHITE_LIST
				
				//setting changes
				try {
					client.setMACAddress(macAddress1);
				} catch (IllegalArgumentException e) {
					setResult(FAIL);
					macAddress1 = null;
					System.out.println("[WIFIACC_004_EditingMacAddress][execute()] MacAddress is invalid  "+macAddress1);
				}
				
				if(wifiClientInfoList.size() < 10){
					
					try {
						isAdded = wifiClientInfoList.add(client);
					} catch (NullPointerException e) {
						isAdded = false;
						System.out.println("[WIFIACC_004_EditingMacAddress][execute()] client object is null"+ client);
					} catch (ClassCastException ce) {
						isAdded = false;
						System.out.println("[WIFIACC_004_EditingMacAddress][execute()] ClassCast is invalid");
					}
					
					if(isAdded){
						
						//committed changes
						try {
							wifiClientInfoList.commit();
							isAdded = true;
						} catch (WifiException e) {
							
							if(e.getExceptionID() == WifiException.WIFI_CLIENT_INFO_LIST_COMMIT_FAILED){
								isAdded = false;
								System.out.println("[WIFIACC_004_EditingMacAddress][execute()] Saving ClientInfoList is failed"+ e.getExceptionID()+":"+e.getMessage());
							}
						}
						
					}else{
						isAdded = false;
						System.out.println("[WIFIACC_004_EditingMacAddress][execute()] Adding WifiClientInfo into is failed WifiClientInfoList");
					}
					
				}else{
					isAdded = false;
					System.out.println("[WIFIACC_004_EditingMacAddress][execute()] WifiClientInfoList is Full");
				}
				
			}else{
				
				isAdded = false;
				System.out.println("[WIFIACC_004_EditingMacAddress][execute()] Deleting WifiClientInfo into is failed WifiClientInfoList");
				
			}
		}else{
			isAdded = false;
			System.out.println("[WIFIACC_004_EditingMacAddress][execute()] WifiClientInfo is null "+client);
		}
	
	//changes are done properly then testcase is PASS
	if(isAdded){
		setResult(PASS);
	}else{
		setResult(FAIL);
	}
		
	System.out.println("[WIFIACC_004_EditingMacAddress][execute()] Exit from execute()");
		
	    	

	}

	
	
	public void unInit() {
	
		
		System.out.println("[WIFIACC_004_EditingMacAddress][unInit()] Enter into unInit()");
		
		tcp = null;
		wifiManager = null;
		wifiClientInfoList = null;
		client = null;
		
		isAdded = false;
		isAccessListEmpty = true;
		
		accessListTypeString = null;
		
		System.out.println("[WIFIACC_004_EditingMacAddress][unInit()] Exit into unInit()");
		
		
		
 	}
 	

}
