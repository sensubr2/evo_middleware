package com.nds.droid.app.testcases.PinManagerNVRAMExplicitSTB2;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;

/**
 * Checking for setEnable() by passing invalid pin type,set boolean state as
 * false and verify it with isEnable
 **/
public class TestCase8a extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private boolean status = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase8a:init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		return true;
	}

	public void execute() {
		TestLog.debug("Inside TestCase8a:execute()");
		int pinType = -1;
		try {

			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is --->" + pinType);

			pinMgr.setEnable(pinType, false);
			status = pinMgr.isEnabled(pinType);

		} catch (PinException e) {

			TestLog.debug("status ---> " + status);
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
		TestLog.debug("Inside TestCase8a:uninit()");
		pinMgr = null;
		tcp = null;

	}

}
