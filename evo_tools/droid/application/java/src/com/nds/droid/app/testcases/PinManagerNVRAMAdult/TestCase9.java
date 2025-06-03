package com.nds.droid.app.testcases.PinManagerNVRAMAdult;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;

/** Checking for number of tries left by passing valid pin type **/
public class TestCase9 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private boolean status = false;
	private int pinType = -1;
	private boolean pinVerifier = false;
	private byte[] pin = new byte[4];
	private int tries;
	private int maxTries;
	private boolean pinLocked = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside Testcase9:init()");
		pinMgr = PinManager.getInstance();
		tcp = param;

		try {

			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");

			maxTries = ParameterExtractor.getIntParamValue(tcp, "MAX_TRIES");
			TestLog.debug("Maximum number of tries is  ---->" + maxTries);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
		}

		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase9:execute()");

		while (tries < maxTries) {
			try {

				pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"PIN1"));
				pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"PIN2"));
				pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"PIN3"));
				pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"PIN4"));

				pinVerifier = pinMgr.verify(pin, pinType, true);

				tries++;

			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException-->" + e.getMessage());
				setResult(FAIL);
			} catch (PinException e) {

				TestLog.debug("pinVerifier is --->" + pinVerifier);
				TestLog.debug("Pin is Locked  -->" + e.getMessageId());
				if (e.getMessageId() == PinException.PIN_LOCKED) {
					try {
						TestLog.debug("Number of tries left is---> "
								+ pinMgr.getTriesLeft(pinType));

						if (pinMgr.getTriesLeft(pinType) == 0) {
							status = true;
						} else {
							status = false;
						}
					} catch (PinException e1) {
						TestLog.debug("Pin Exception at e1---> "
								+ e1.getMessageId());
						status = false;
					}
				}

				break;
			}
		}

		if (status) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {

		TestLog.debug("Inside Testcase9:unInit()");
		pinMgr = null;
		tcp = null;

	}

}
