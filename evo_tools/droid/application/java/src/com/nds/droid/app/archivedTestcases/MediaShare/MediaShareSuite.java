package com.nds.droid.app.testcases.MediaShare;

/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   MediaShare
 *  File Name               :   MediaShareSuite.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;

public class MediaShareSuite extends Suite {

	static int discoverDeviceType = DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS;

	static int deviceFilter = DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MEDIASHARE;

	public void init(TestCaseParam arg0) {

	}

	public void unInit() {

	}
	
}
