package com.nds.droid.app.testcases.PinManagerCardExplicit;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinType;

/**
 * Checking for setEnable() by passing invalid pin type,set boolean state as
 * false and verify it with isEnable
 **/
public class TestCase8a extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private boolean enable_status = false;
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
			enable_status = pinMgr.isEnabled(pinType);

		} catch (PinException e) {

			TestLog.debug("Default enabled??? ---> " + enable_status);

			TestLog.debug("Pin Message ID is --->" + e.getMessageId());

			if (e.getMessageId() == PinException.PIN_TYPE_NOT_SUPPORTED) {
				status = true;

			}

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
			status = false;
		}

		if (status) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog.debug("Inside TestCase8a:uninit()");
		pinMgr = null;
		tcp = null;

	}

}
