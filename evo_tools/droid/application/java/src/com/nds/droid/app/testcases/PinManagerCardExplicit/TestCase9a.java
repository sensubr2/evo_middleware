package com.nds.droid.app.testcases.PinManagerCardExplicit;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinType;

/** Checking for number of tries left by passing invalid pin type **/

public class TestCase9a extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private int pinType = -1;
	private byte[] pin = new byte[4];
	private int triesLeft;
	private boolean status = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase9a:init()");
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

		TestLog.debug("Inside TestCase9a:execute()");

		try {

			pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN1"));
			pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN2"));
			pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN3"));
			pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN4"));

			triesLeft = pinMgr.getTriesLeft(pinType);

		} catch (PinException e) {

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

		TestLog.debug("Inside TestCase9a:unInit()");
		pinMgr = null;
		tcp = null;

	}

}
