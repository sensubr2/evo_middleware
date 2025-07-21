/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *  Project Name        :  Service/Droid
 *  Task/Module Name    :  Services
 *  File Name           :  ServiceInformationSuite.java
 *  Author              :  Ajayk         
 *****************************************************************************/

package com.nds.droid.app.testcases.ServiceInformation;

import java.io.IOException;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.ClientProfile;

public class ServiceInformationSuite extends Suite {

	private String suiteName = " ServiceInformationSuite ";
	public static int SUB_CATEGORY_HAVING_EMPTY_SERVICE = 0;
	public static int SUB_CATEGORY_HAVING_VALID_SERVICE = 0;
	public static int MAX_FAVOURITE_SERVICES;
	public static int MAX_BLOCKED_SERVICES;
	public static final int DVB_SERVICE_MASK = -25;
	public static final int DVB_SERVICE_GUIDE_MASK = -8763;
	public static final int END_CHANNEL_NUMBER = 5999;

	public void init(TestCaseParam param) {
		ClientProfile clientProfile = ClientProfile.getInstance();
		try {
			TestLog.debug("inside init of event Suite");

			MAX_FAVOURITE_SERVICES = clientProfile
					.getClientMaxNumFavouriteServices();
			MAX_BLOCKED_SERVICES = clientProfile
					.getClientMaxNumBlockedServices();
			DroidConfig drcfg = new DroidConfig();

			drcfg.openDroidCfgFile();

			SUB_CATEGORY_HAVING_EMPTY_SERVICE = drcfg.getInteger(
					"SERVICEINFORMATION", "EMPTY_SERIVCE_GENRE");
			SUB_CATEGORY_HAVING_VALID_SERVICE = drcfg.getInteger(
					"SERVICEINFORMATION", "VALID_SERIVCE_GENRE");
			TestLog.debug(suiteName + " SUB_CATEGORY_HAVING_EMPTY_SERVICE = "
					+ SUB_CATEGORY_HAVING_EMPTY_SERVICE);
			TestLog.debug(suiteName + " SUB_CATEGORY_HAVING_VALID_SERVICE = "
					+ SUB_CATEGORY_HAVING_VALID_SERVICE);
			drcfg.closeFile();

			TestLog.debug(suiteName + " file closed successfully");
		} catch (IOException e) {
			TestLog.debug(suiteName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(suiteName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}
		stall(20000);
	}

	public void unInit() {
		TestLog.debug("" + suiteName + "inside uninit of event suite");
	}
}
