
/* ***************************************************************************
 *  Copyright (c) 2026  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Antipiracy
 *  File Name           :  AntipiracySuite.java
 *  Author              :  Synamedia
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Antipiracy;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Suite for validating FP monitoring configuration and sanction notification.
 * The suite tunes to a configured SD clear service, then runs tests that read FP monitoring diagnostics and,
 * when monitoring is enabled, check the timeout configuration and sanction notification on SD scrambled service.
 */
public class AntipiracySuite  extends Suite{

	public void init(TestCaseParam param) {

		TestLog.debug("Inside init of Antipiracy Suite");
	}


	public void unInit() {
		TestLog.debug("Inside uninit of Antipiracy Suite");
	}

}
