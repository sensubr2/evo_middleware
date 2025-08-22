/*****************************************************************************
 *  
 *  Copyright (c) 2025  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  ServiceInformation
 *  File Name           :  ServiceInformationSuite.java
 *  Author              :  Basavant         
 *****************************************************************************/

package com.nds.droid.app.testcases.ServiceInformation;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.system.ClientProfile;

public class ServiceInformationSuite extends Suite {

	private String suiteName = " ServiceInformationSuite ";
	public static int MAX_BLOCKED_SERVICES;
	public static final int DVB_SERVICE_MASK = -25;
	public static final int DVB_SERVICE_GUIDE_MASK = EnhancedServiceFilter.SVC_TYPE_ALL_MASK;
	public static final int END_CHANNEL_NUMBER = 5999;

	public void init(TestCaseParam param) {
		ClientProfile clientProfile = ClientProfile.getInstance();
		TestLog.debug("inside init of ServiceInformationSuite");
		MAX_BLOCKED_SERVICES = clientProfile
				.getClientMaxNumBlockedServices();
		stall(20000);
	}

	public void unInit() {
		TestLog.debug("" + suiteName + "inside uninit of ServiceInformationSuite");
	}
}
