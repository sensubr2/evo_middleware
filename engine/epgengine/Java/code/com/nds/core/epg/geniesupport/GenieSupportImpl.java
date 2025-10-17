//[FEATURE_GENIE_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.epg.geniesupport
 *  File Name           :  geniesupportImpl.java
 *  Author              :  Basawaraj P
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.geniesupport;

import com.nds.epg.appbase.JNI;
import com.nds.epg.geniesupport.GenieSupport;
import com.nds.epg.geniesupport.MediaConnection;
import com.nds.epg.geniesupport.RfFrontEndDevice;
import com.nds.epg.geniesupport.UserIOKeyDevice;
import com.nds.epg.si.service.ServiceLocator;

public class GenieSupportImpl extends GenieSupport {

	public void setEthernetConnectionState(boolean state) {

		int status = natSetEthernetConnectionState(state);
		if (status != JNI.OK) {
			System.out.println("natSetEthernetConnectionState status: "
					+ status);
			}
	}

	public int setUserIOKey(UserIOKeyDevice userIOKeyDeviceInfo) {

		int status = natSetUserIOKey(userIOKeyDeviceInfo);
		if (status != JNI.OK) {
			System.out.println("natSetUserIOKey status: " + status);
		}

		return status;
	}

	public void blockUnblockExternalKeys(boolean externalKeyFlag) {

		int status = natBlockUnblockExternalKeys(externalKeyFlag);
		if (status != JNI.OK) {
			System.out.println("natBlockUnblockExternalKeys status: " + status);
		}
	}

	
	public void saveCurrentTime() {

		int status = natSaveCurrentTime();
		if (status != JNI.OK) {
			System.out.println("natSaveCurrentTime status: " + status);
		}
	}

	public int setRfFrontEnd(RfFrontEndDevice rfFrontEndDeviceInfo) {
		
		int status = natSetRfFrontEnd(rfFrontEndDeviceInfo);
		if (status != JNI.OK) {
			System.out.println("natSetRfFrontEnd status: " + status);
		}

		return status;
	}

	public void postEvent(int eventId) {
		natGenieSelfPost(eventId, null);
	}

	public int setUserQuotaPercentage(short percentage){
		
		int status = natSetUserQuotaPercentage(percentage);
		if (status != JNI.OK) {
			System.out.println("natSetUserQuotaPercentage status: " + status);
		}
		return status;		
	}

	public boolean setHdmiStatus(boolean hdmiState) {
		boolean status = natSetHdmiStatus(hdmiState);
		if(!status)
		{
			System.out.println("natSetHdmiStatus status: " + status);
		}

		return status;
	}

	public boolean setUsbStatus(int deviceId, boolean usbState) {
		
		boolean status = natSetUsbStatus(deviceId, usbState);
		if(!status)
		{
			System.out.println("natSetUsbStatus status: " + status);
		}
	
		return status;
	}

	public boolean setSmartCardStatus(byte smartCardStatus){
		boolean status = false;
	
		if((smartCardStatus >= 0) && (smartCardStatus <= 4))
		{
			status = natSetSmartCardStatus(smartCardStatus);
			if(!status)
			{
				System.out.println("setSmartCardStatus, natSetSmartCardStatus status: " + status);
			}
		}
		else
		{
			System.out.println("setSmartCardStatus, smartCardStatus: " + smartCardStatus + " wrong parameter !!! value must be between 0-2 ");
		}
		
		System.out.println("setSmartCardStatus exit, status: "+status);
		
		return status;
	}
	
	private boolean validateMediaConnParamValue(final int mediaConnectionType, final Object value) {
		boolean retVal = false;
		switch (mediaConnectionType) {
		case MediaConnection.MEDIA_CONNECTION_TYPE_LIVE:
		case MediaConnection.MEDIA_CONNECTION_TYPE_SI:
			retVal = true;
			break;
		case MediaConnection.MEDIA_CONNECTION_TYPE_RECORD:
			if ((null != value) && (value instanceof ServiceLocator)) {
				retVal = true;
			}
			else{
				System.out.println("validateMediaConnParamValue value is not ServiceLocator for RECORD media conn");
			}
			break;
		default:
			System.out.println("validateMediaConnParamValue invalid mediaConnectionType");
			break;
		}
		return retVal;
	}
	
	/** 
	 * Get media connection details
 	 * @param mediaConnectionType - media connection type like LIVE, RECORD, SI
 	 * @param mediaConnectionParam - media connection type parameter (ex : service locator for RECORD)
 	 * returns: MediaConnection in case of success; null in case of failure
	 */
	public MediaConnection getMediaConnection(int mediaConnectionType, Object mediaConnectionParam){
		int status = 0;
	
		if (!validateMediaConnParamValue(mediaConnectionType, mediaConnectionParam)) {
			System.out.println("getMediaConnection validateMediaConnParamValue failed");
			throw new IllegalArgumentException();
		}

		MediaConnection mediaConnection = new MediaConnectionImpl();
		
		status = natGetMediaConnectionDetails(mediaConnectionType,mediaConnectionParam, mediaConnection);
		if (status != JNI.OK) {
			System.out.println("natGetMediaConnectionDetails failed status: "
					+ status);
			mediaConnection = null;
		}
		return mediaConnection;
	}

    /** 
     * Get cmaf test automation server ip address
     * return: cmaf automation Server Address on success 
     * 		   null on failure
     */
    public String getCmafTestAutomationServerAddress()
    {
        String cmafServerAddress = natgetCmafTestAutomationServerAddress();
        if (cmafServerAddress == null) {
           System.out.println("natgetCmafTestAutomationServerAddress cmaf automation server not configured ");
        }
        else
        {
            System.out.println("natgetCmafTestAutomationServerAddress returned with ServerAddress "+cmafServerAddress);
        }
        return cmafServerAddress;
    }
	
	public boolean setRFLowBatteryLevel(byte batteryLevel) {
		boolean status = false;

		if ((batteryLevel >= 0) && (batteryLevel <= 100)) {
			status = natRFRemoteSetBatteryLevel(batteryLevel);
			if (!status) {
				System.out
						.println("natSetBatteryLevel, natSetBatteryLevel status: "
								+ status);
			}
		} else {
			System.out.println("natSetBatteryLevel, smartCardStatus: "
					+ batteryLevel
					+ " wrong parameter !!! value must be between 0-100 ");
		}

		System.out.println("setRFLowBatteryLevel exit, status: " + status);

		return status;
	}

    /** 
     * Get media subtitle status
     * returns: boolean true if subtitle is displayed, else false
     */
	public int getSubtitleStatus(){
		int status = 0;
	
		status = natgetSubtitleStatus();

		return status;
	}

	public int setHousekeepingConfig(int start_time, int end_time,int rule_mask,int hk_reason,int threshold_time) {
		int status = 0;
			status = natsetHousekeepingConfig(start_time,end_time,rule_mask,hk_reason,threshold_time);
			return status;
		}

	public String getEnvValue(String test_name)
	{
		String testName =natgetEnvValue(test_name);
		if(testName == null)
		{
			System.out.println("getEnvValue exit, testName: is null ");
		}
		else
		{
			System.out.println("getEnvValue exit, testName:"+testName);
		}
		return testName;
	}
	
	/*************************** Native methods *************************/
	
	private native static int natSetEthernetConnectionState(boolean state);

	private native static int natSetUserIOKey(
			UserIOKeyDevice userIOKeyDeviceInfo);

	private native static int natBlockUnblockExternalKeys(
			boolean externalKeyFlag);
	
	private native static int natSaveCurrentTime();

	private native static int natSetRfFrontEnd(
			RfFrontEndDevice rfFrontEndDeviceInfo);	
	
	private native static void natGenieSelfPost(int eventId, Object payloadObj);

	private native static int natSetUserQuotaPercentage(short percentage);

	private native static boolean natSetHdmiStatus(boolean hdmiFlag);

    private native static boolean natSetUsbStatus(int deviceId, boolean usbState);

	private native static boolean natSetSmartCardStatus(byte smartCardStatus);

	private native static boolean natRFRemoteSetBatteryLevel(byte batteryLevel);
	
	private native static int natGetMediaConnectionDetails(int mediaConnectionType, Object mediaConnectionParam, MediaConnection mediaConnection);

	private native static String natgetCmafTestAutomationServerAddress();
	
	private native static int natgetSubtitleStatus();

	private native static int natsetHousekeepingConfig(int start_time,int end_time,int rule_mask,int hk_reason,int threshold_time);

	private native static String natgetEnvValue(String test_name);
}
//[FEATURE_GENIE_SUPPORT_END]//
