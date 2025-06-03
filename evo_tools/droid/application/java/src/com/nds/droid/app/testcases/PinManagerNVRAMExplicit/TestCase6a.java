package com.nds.droid.app.testcases.PinManagerNVRAMExplicit;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinType;

/** Checking for default password set pin type by passing invalid pin type **/

public class TestCase6a extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private boolean default_enable = false;
	private boolean status = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase6a:init()");
		tcp = param;
		pinMgr = PinManager.getInstance();
		return true;
	}

	public void execute() {

		int pinType = -1;
		TestLog.debug("Inside TestCase6a:execute()");
		try {
			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is --->" + pinType);
			default_enable = pinMgr.isDefaultPasswordChanged(pinType);

		} catch (PinException e) {

			TestLog.debug("Default enabled??? ---> " + default_enable);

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
		TestLog.debug("Inside TestCase6a:uninit()");
		pinMgr = null;
		tcp = null;
	}

}
