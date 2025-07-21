package com.nds.droid.app.testcases.PinManagerNVRAMExplicit;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;

/**
 * Checking for setEnable() by passing valid pin type, boolean state as false
 * and verifying it with isEnable
 **/
public class TestCase8 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	boolean enable_status = false;
	boolean status = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase8:init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		return true;
	}

	public void execute() {
		TestLog.debug("Inside TestCase8:execute()");
		int pinType = -1;
		try {

			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is --->" + pinType);
			pinMgr.setEnable(pinType, false);
			status = pinMgr.isEnabled(pinType);
			TestLog.debug("status is --->" + status);

		} catch (PinException e) {
			TestLog.debug("PinException-->" + e.getMessageId());

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
		}

		if (status) {
			setResult(FAIL);
		} else {
			setResult(PASS);
		}

	}

	public void unInit() {
		TestLog.debug("Inside TestCase8:uninit()");
		pinMgr = null;
		tcp = null;

	}

}
