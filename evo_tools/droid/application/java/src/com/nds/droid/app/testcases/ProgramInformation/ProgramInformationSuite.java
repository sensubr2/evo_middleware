/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  ProgramInformation
 *  File Name           :  ProgramInformationSuite.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInformation;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

public class ProgramInformationSuite extends Suite {

	public void init(TestCaseParam param) {

		TestLog.debug("ProgramInformationSuite: inside init");
		try {
			ServiceSelector serviceSelector = new ServiceSelector();
			TestLog.debug("tuning to channel:");
			serviceSelector.tuneToChannelByIndex(0);
			stall(240000);
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException:");
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException:");
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException:");
		} catch (StreamException e) {
			TestLog.debug("StreamException:");
		}

	}

	public void unInit() {
		TestLog.debug("ProgramInformationSuite: inside uninit");

	}

}
