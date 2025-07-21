package com.nds.droid.app.testcases.PinManagerNVRAMAdult;

import com.nds.droid.app.helper.ParameterExtractor;


import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;

/** Check whether card is locked or not by passing valid pin type **/
public class TestCase5 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private boolean status = false;
	private boolean lock_status = false;
	private int tries;
	private int maxTries;

	private byte[] pin = new byte[4];

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase5:init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		return true;
	}

	public void execute() {

		int pinType = -1;
		TestLog.debug("Inside TestCase5:execute()");

		try {

			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is ---->" + pinType);

			maxTries = ParameterExtractor.getIntParamValue(tcp, "MAX_TRIES");
			TestLog.debug("Maximum number of tries is  ---->" + maxTries);

			while (tries < maxTries) {
				pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"PIN1"));
				pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"PIN2"));
				pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"PIN3"));
				pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"PIN4"));

				lock_status = pinMgr.verify(pin, pinType, true);
				tries++;

			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
			status = false;
		} catch (PinException e) {
			TestLog.debug("PinException at e -->" + e.getMessageId());
			if (e.getMessageId() == PinException.PIN_LOCKED) {
				try {
					status = pinMgr.isLocked(pinType);

				} catch (PinException e1) {
					TestLog.debug("PinException  e1 -->" + e1.getMessageId());
					status = false;

				}
			} else {
				status = false;
			}
		}

		if (status) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog.debug("Inside TestCase5:uninit()");
		pinMgr = null;
		tcp = null;

	}

}
