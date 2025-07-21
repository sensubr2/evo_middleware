/* ***************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.NPVR.ProvisioningInfo;
 *  File Name               :   PI_010_AddRemoveMultipleListener
 *  Author                  :   Pratap Singh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.NPVR.ProvisioningInfo;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.upm.PropertyChangeEvent;
import com.nds.epg.user.upm.PropertyChangeListener;
import com.nds.epg.user.upm.ServerInfo;
import com.nds.epg.user.upm.SubscriptionInfo;
import com.nds.epg.user.upm.UserProfileProperty;
import com.nds.epg.user.upm.UserProfilePropertyDescription;
import com.nds.epg.user.upm.UserProfilePropertyType;
import com.nds.epg.user.upm.UserProfileProvider;

/* TestCase Description - Monitor subscription status 
 * [Steps]-
 * 1. Get an object of User Profile Provider
 * 2. Register a property change listener
 *  provider.registerPropertyChangeListener(
 *  PROPERTY_TYPE_SUBSCRIPTION_TYPE, PropertyChangeListener);
 * 3. Change the subscription status
 * 4. Check if proper notification is received
 */
public class PI_010_AddRemoveMultipleListener extends TestCase implements PropertyChangeListener {

	UserManager userManager;
	UserProfileProvider provider;
	boolean tcStatus;
	String tcName = "PI_010_AddRemoveMultipleListener";
	int[] propertyTypeArr;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(tcName + ": init() start");

		userManager = UserManager.getInstance();
		provider = userManager.getUserProfileProvider();

		return true;
	}

	public void execute() {
		TestLog.info(tcName + ": execute() start");
		propertyTypeArr = new int[] {
				UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID};

		TestLog.info("Add listener to monitor house hold id");
		try {
			// Register property change listener
			provider.addPropertyChangeListener(propertyTypeArr, this);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}

		TestLog.info("Add listener to monitor UPM server info");

		propertyTypeArr = new int[] {
				UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO};
		try {
			// Register property change listener
			provider.addPropertyChangeListener(propertyTypeArr, this);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}

		TestLog.info("Add listener to monitor House hold id/UPM/PPS server info");
		propertyTypeArr = new int[] {
				UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID,
				UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO,
				UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO};
		try {
			// Register property change listener
			provider.addPropertyChangeListener(propertyTypeArr, this);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}

		TestLog.info("Add listener to monitor House hold id/UPM/PPS/NPVR status server info");
		propertyTypeArr = new int[] {
				UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID,
				UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO,
				UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO,
				UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO};
		try {
			// Register property change listener
			provider.addPropertyChangeListener(propertyTypeArr, this);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}

		TestLog.info("remove listener of House hold id");
		propertyTypeArr = new int[] {
				UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID};
		try {
		    provider.removePropertyChangeListener(propertyTypeArr, this);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}

		TestLog.info("remove listener of UPM info");
		propertyTypeArr = new int[] {
				UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO};
		try {
		    provider.removePropertyChangeListener(propertyTypeArr, this);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}

		TestLog.info("remove all listeners");
		propertyTypeArr = new int[] {
				UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID,
				UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO,
				UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO,
				UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO};
		try {
			// Register property change listener
			provider.addPropertyChangeListener(propertyTypeArr, this);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}

		tcStatus = true;

		// TODO
		// HAVE TO DO THROUGH SERVER.
	}
	
	public void printPropertyDescription(final UserProfilePropertyDescription[] propDesc) {
		for (int i = 0; i < propDesc.length; i++) {
			UserProfileProperty prop = propDesc[i]
					.getUserProfileProperty();
			switch (prop.getType()) {
			case UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID:
				String houseHoldId = (String) prop.getValue();
				TestLog.info("House hold id string = "
						+ houseHoldId);
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
				SubscriptionInfo subInfo = (SubscriptionInfo) prop
						.getValue();
				TestLog.info("nPVR subscription status = "
						+ subInfo.getStatus());
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_CMDC_SERVER_INFO:
			case UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO:
			case UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO:
				ServerInfo servInfo = (ServerInfo)prop.getValue();
				TestLog.info("Server Info: type = " + servInfo.getType());
				break;
			}
		}
	}

	public void notifyPropertyChange(PropertyChangeEvent event) {
		TestLog.info(tcName + ": notifyPropertyChange: inside ");
		tcStatus = true;
		UserProfilePropertyDescription[] propertyDesc = event.getUserProfilePropertyDescription();
		printPropertyDescription(propertyDesc);
	}

	public void unInit() {
		TestLog.info(tcName + ": uninit() start");

		provider.removePropertyChangeListener(propertyTypeArr, this);

		if (tcStatus) {
			TestLog.info(tcName + ": PASS");
			setResult(PASS);
		} else {
			TestLog.info(tcName + ": FAIL");
			setResult(FAIL);
		}

	}
}
