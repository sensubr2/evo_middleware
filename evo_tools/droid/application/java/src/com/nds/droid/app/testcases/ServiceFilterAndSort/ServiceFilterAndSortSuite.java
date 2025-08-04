/*****************************************************************************
 *  
 * Copyright (c) 2025  : Synmedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *  Project Name        :  Service/Droid
 *  Task/Module Name    :  Services
 *  File Name           :  ServiceFilterAndSortSuite.java
 *  Author              :  Basavantakumar
 *****************************************************************************/

package com.nds.droid.app.testcases.ServiceFilterAndSort;

import java.io.IOException;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.ClientProfile;

public class ServiceFilterAndSortSuite extends Suite {

	private String suiteName = " ServiceFilterAndSortSuite ";
	public static int DEFAULT_NETWORK_ID = 0;
	public static final int DVB_SERVICE_MASK = -25;
	public static final int DVB_SERVICE_GUIDE_MASK = -8763;
	public static final int END_CHANNEL_NUMBER = 5999;

	public void init(TestCaseParam param) {
		ClientProfile clientProfile = ClientProfile.getInstance();
		try {
			System.out.println("Inside init of ServiceFilterAndSort Suite");

			DroidConfig drcfg = new DroidConfig();

			drcfg.openDroidCfgFile();

			DEFAULT_NETWORK_ID = drcfg.getInteger("NETWORK_ID", "DEFAULT_NETWORK_ID");		// BAT ONID described as per DeliveryID in Evo-DB

			drcfg.closeFile();

			System.out.println(suiteName + " file closed successfully");
		} catch (IOException e) {
			System.out.println(suiteName
					+ "IOException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			System.out.println(suiteName
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}
		stall(5000); // 5 Second wait to verify the status on TV screen
	}

	public void unInit() {
		System.out.println(" " + suiteName + "inside uninit of event suite");
	}
}
