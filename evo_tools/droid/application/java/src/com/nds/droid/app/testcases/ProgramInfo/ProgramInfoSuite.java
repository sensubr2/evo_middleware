package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

public class ProgramInfoSuite extends Suite {

	ServiceSelector serviceSelector = new ServiceSelector();

	public void init(TestCaseParam param) {

		TestLog.debug("inside suite init:");
		try {
			TestLog.debug("tunning to channel:");
			serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
					param, "CHANNEL_NUMBER"));
			stall(180000);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Got IllegalArgumentException:");
		} catch (ServiceNotFoundException e) {
			TestLog.debug("Got ServiceNotFoundException:");
		} catch (InvalidLocatorException e) {
			TestLog.debug("Got InvalidLocatorException:");
		} catch (StreamException e) {
			TestLog.debug("Got StreamException:");
		}
	}

	public void unInit() {
		TestLog.debug("inside suite init:");

	}

}
