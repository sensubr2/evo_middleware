package com.nds.droid.app.testcases.PinManagerNVRAMExplicitSTB2;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;

/**
 * Checking for setEnable() by passing valid pin type,set boolean state as true
 * and verify it with isEnable
 **/
public class TestCase7 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private boolean enable_status = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase7:init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		return true;
	}

	public void execute() {
		TestLog.debug("Inside TestCase7:execute()");
		int pinType = -1;
		try {

			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is --->" + pinType);

			pinMgr.setEnable(pinType, true);
			enable_status = pinMgr.isEnabled(pinType);

			TestLog.debug("enable_status is --->" + enable_status);

		} catch (PinException e) {
			TestLog.debug("enable_status--->" + enable_status);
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
		TestLog.debug("Inside TestCase7:uninit()");
		pinMgr = null;
		tcp = null;

	}

}
