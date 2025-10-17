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
 *  Task/Module Name    :  com.nds.epg.geniesupport
 *  File Name           :  geniesupport.java
 *  Author              :  Basawaraj P
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.geniesupport;


import com.nds.core.epg.geniesupport.GenieSupportImpl;
import com.nds.epg.geniesupport.MediaConnection;


public abstract class GenieSupport {

	public static GenieSupport _Instance = null;

	public static final byte REMOVE_SMART_CARD = 0; /* use to set smart card remove */
	public static final byte INSERT_SMART_CARD = 1; /*use to insert card */
	public static final byte INSERT_WRONG_CARD = 2; /* use to insert worng card */
	public static final byte DEACTIVATE_CARD_OSD_6 = 3;/* use to Deactivate  card */
	public static final byte ACTIVATE_CARD_OSD_6 = 4;/* use to activate card */

	/**
	 * To return an instance of Genie Support class.
	 * return GenieSupportImpl
	 */
	public static GenieSupport getInstance() {
		if (_Instance == null) {
			_Instance = new GenieSupportImpl();
		}
		return _Instance;

	}

	/**
	 * To simulate ethernet removed usecase.
	 * 
	 * param: state = FALSE -> ethernet removed(disconnect state). 
	 * 				  TRUE -> reset back(connected state).
	 * 
	 * return: void
	 */
	public abstract void setEthernetConnectionState(boolean state);

	/**
	 * To simulate Remote(IR) and Front panel key press. 
	 * 
	 * param: userIOKeyDeviceInfo = below details to be passed 
	 * - setKeyValue() -> refer CoreEventCodes for values 
	 * - setKeyType() -> KEY_TYPE_IR for IR(remote)
	 * 					 key type KEY_TYPE_FP for FP(front panel) key type 
	 * 
	 * return: JNI_OK on success 
	 *         JNI_ERROR on failure 
	 *         JNI_PARAM_ERROR on invalid param
	 * 
	 * Info: genie test should first disable IR & FP keys by calling
	 * blockUnblockExternalKeys() with TRUE than call setUserIOKey() function to
	 * pass EV keys to perform operation, at the end of test again call
	 * blockUnblockExternalKeys() with FALSE to reset.
	 */
	public abstract int setUserIOKey(UserIOKeyDevice userIOKeyDeviceInfo);

	/**
	 * To Block and Unblock IR/FP keys. param: externalKeyFlag = TRUE -> to
	 * Block keys FALSE -> to UnBlock keys return: void
	 */
	public abstract void blockUnblockExternalKeys(boolean externalKeyFlag);


	/**
	*  The API will save current NDS UTC time (mutc, mjd) on a file outside box in bin folder used for mounting
	* This is used in EIT Canning to remember box time after reboot as the TDT is acquired from a stored TDT section(not through RF stream) after reboot.
	 */
	public abstract void saveCurrentTime();

	/**
	 * Posts the event, having id "eventId", to the application queue.
	 * 
	 * event-id : 1) 'SelfEventITVExitReasonCode.java' -> For ITV Exit reason
	 * code events
	 */
	public abstract void postEvent(int eventId);

	/**
	 * To simulate RF removed use case. 
	 * 
	 * param: rfFrontEndDeviceInfo = below details to be passed 
	 * - setDeviceNo() -> Tuner Device index 
	 * - setMode() -> Tuner Mode (DVBS/DVBS2/DVBT). 
	 * - setEvent() -> Tuner events(FRONT_END_UNLOCKED to unlock FRONT_END_LOCKED to lock)
	 * 
	 * return: JNI_OK on success 
	 * 		   JNI_ERROR on failure 
	 *         JNI_PARAM_ERROR on invalid param
	 */
	public abstract int setRfFrontEnd(RfFrontEndDevice rfFrontEndDeviceInfo);

	/**
	 * To simulate Full HDD usecase for disk type Internal, External and USB.
	 * 
	 * param: 
	 * percentage = user quota size in percentage(it should be inbetween
	 * 1 to 100 range) 
	 * 
	 * return: JNI_OK on success 
	 * 		   JNI_ERROR on failure
	 * 		   JNI_PARAM_ERROR on invalid param(if percentage value is not inbetween 1 to 100)
	 * 
	 */
	public abstract int setUserQuotaPercentage(short percentage);

	/** 
	 * To simulate HDMI removed usecase.
 	 * param: hdmiState = FALSE -> simulates HDMI disconnected.
 	 * 					= TRUE -> resets(HDMI connect)
 	 * returns: TRUE on success
 	 * 			FALSE on failure
	 */
	public abstract boolean setHdmiStatus(boolean hdmiState);	

	/** 
	 * To simulate USB/SATA/WIFI device unplugged and plugged use case.
 	 * param: deviceId; use getDeviceHandle() for getting device id from Device.java class 
 	 * 		  usbState; FALSE -> simulates unplugged state.
 	 * 				    TRUE -> resets(plugged state)
 	 * returns: TRUE on success
 	 * 			FALSE on failure
	 */
	public abstract boolean setUsbStatus(int deviceId, boolean usbState);

	/**
     * To simulate smartcard removed/insert/wrong_card usecase.
     * param: smartCardState = REMOVE_SMART_CARD (0) - smart card remove(to display OSD 1("Please insert your card(1)"))
     *                INSERT_SMART_CARD (1) - smart card insert(to remove OSD 1 or OSD 2)
     *                INSERT_WRONG_CARD (2) - wrong card insert(to display OSD 2("Inserted card is not a viewing card(2)"))
     *                DEACTIVATE_CARD   (3) - Deactivate card (to display B003 OSD)
     *                ACTIVATE_CARD     (4) - Activate Card
     
     * returns: TRUE on success
     *       FALSE on failure
	 *
     * Usecase 1 : remove smart card
     *		 To simulate, 
     *       1) first set "smartCardStatus" = 0(remove smartcard), and 
     *       2) at the end of testcase(before exting) reset back by setting "smartCardStatus" = 1(insert smartcard).
     * Usecase 2 : insert wrong card
     *		 To simulate, 
     *       1) first set "smartCardStatus" = 0(remove smartcard), than 
     *       2) set "smartCardStatus" = 2(insert wrong smartcard), than 
     *       3) at the end of testcase(before exting) reset back by setting, "smartCardStatus" = 0(remove wrong smartcard) and 
     *          "smartCardStatus" = 1(insert smartcard).
     *        
     *
     *  
	 */
	public abstract boolean setSmartCardStatus(byte smartCardStatus);

	/** 
	 * Get media connection details
 	 * @param mediaConnectionType - media connection type like LIVE, RECORD, SI
 	 * @param mediaConnectionParam - media connection type parameter (ex : service locator for RECORD)
 	 * returns: MediaConnection in case of success; null in case of failure
	 */
	public abstract MediaConnection getMediaConnection(int mediaConnectionType, Object mediaConnectionParam);
	
    /** 
     * Get cmaf test automation server ip address
     * return: cmaf automation Server Address on success 
     * 		   null on failure
     */
    public String getCmafTestAutomationServerAddress()
    {
        return null;
    }
	
	/** 
	 * To simulate low battery event on RF Remote.
 	 * param: batteryLevel = Battery Percentage to be simulated.
 	 * 					
 	 * returns: TRUE on success
 	 * 			FALSE on failure
	 */
	public abstract boolean setRFLowBatteryLevel(byte batteryLevel);	

	
	/** 
     * Get subtitle stauts
     * returns: boolean true if subtitle is displayed, else false
     */
    public abstract int getSubtitleStatus();
	/*
		SetHousekeeing configuration
			start_time - Start time of update task
			end-time - endtime of update task to validate the time (mainly used for CHECK_ACTIVITYSET_TIME_BOUNDARY rule)
			rule_mask- Rule mask to start the update task
					CHECK_RULE_INVALID = 0,
					CHECK_NONE = 0x0001,
					CHECK_DAILY_EIT_SCAN_PENDING = 0x0002,
					CHECK_NO_PVR_ACTIVITY_SCHEDULED = 0x0004,
					CHECK_SERVICE_SCAN_COMPLETION = 0x0008,
					CHECK_EIT_SCAN_COMPLETION = 0x0010,
					CHECK_EIT_STORAGE_COMPLETION = 0x0020,
					CHECK_NIT_UPDATE_FOR_MFN = 0x0040,
					CHECK_NIT_UPDATE_FOR_SGD = 0x0080,
					CHECK_ACTIVITYSET_TIME_BOUNDARY = 0x0100,
					CHECK_HARD_CODED_RULE = 0x0200,
					CHECK_DAILY_SERVICE_SCAN_PENDING = 0x0400,
					CHECK_TDT_ACQUIRED = 0x0800
			hk_reason - When to trigger update task
					STB_WAKEUP_BY_ALARM =0,
					 STB_ENTER_STANDBY=1,
					 STB_RECEIVED_NIT_UPDATE=2
			threshold_time - Maximum time update task can wait to finish the task
				
		*/

	public abstract int setHousekeepingConfig(int start_time, int end_time,int rule_mask,int hk_reason,int threshold_time);
	
	public abstract String getEnvValue(String test_name);
}
//[FEATURE_GENIE_SUPPORT_END]//
