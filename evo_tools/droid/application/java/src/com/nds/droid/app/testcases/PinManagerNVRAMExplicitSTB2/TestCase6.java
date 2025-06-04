package com.nds.droid.app.testcases.PinManagerNVRAMExplicitSTB2;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;

/** Checking for default password set pin type by passing valid pin type **/

public class TestCase6 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private boolean default_enable = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase6:init()");
		tcp = param;
		pinMgr = PinManager.getInstance();
		return true;
	}

	public void execute() {

		int pinType = -1;
		TestLog.debug("Inside TestCase6:execute()");
		try {
			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is --->" + pinType);
			default_enable = pinMgr.isDefaultPasswordChanged(pinType);
			TestLog.debug("default enable is ---> " + default_enable);

		} catch (PinException e) {
			TestLog.debug("default enable is ---> " + default_enable);
			TestLog.debug("PinException--->" + e.getMessageId());
			if (e.getMessageId() == PinException.PIN_TYPE_NOT_SUPPORTED) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog.debug("Inside TestCase6:uninit()");
		pinMgr = null;
		tcp = null;
	}

}
