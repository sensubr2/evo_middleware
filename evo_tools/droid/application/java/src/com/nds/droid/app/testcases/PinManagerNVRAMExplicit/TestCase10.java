package com.nds.droid.app.testcases.PinManagerNVRAMExplicit;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinException;

/** Checking for time left by passing valid pin type **/
public class TestCase10 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private int pinType = -1;
	private byte[] pin = new byte[4];
	private int time_Left;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase10:init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		try {
			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
		}
		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase10::execute()");

		try {

			pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN1"));
			pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN2"));
			pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN3"));
			pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN4"));

			time_Left = pinMgr.getTimeLeft(pinType);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
			setResult(FAIL);
		} catch (PinException e) {
			TestLog.debug("Time Left is -->" + time_Left);
			TestLog.debug("Pin Exception is -->" + e.getMessageId());
			if (e.getMessageId() == PinException.PIN_LOCK_NOT_SUPPORTED) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		}
	}

	public void unInit() {

		TestLog.debug("Inside TestCase10:unInit()");
		pinMgr = null;
		tcp = null;
	}

}
