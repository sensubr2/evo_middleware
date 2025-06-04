package com.nds.droid.app.testcases.PinManagerNVRAMAdult;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;

/** Checking for time left by passing valid pin type **/
public class TestCase10 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private int pinType = -1;
	private boolean pinVerifier = false;
	private byte[] pin = new byte[4];
	private boolean pinLocked = false;
	private int maxTries;
	private int time_left;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside Testcase10:init()");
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
		int tries = 0;

		TestLog.debug("Inside TestCase10:execute()");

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

			} catch (PinException e) {

				TestLog.debug("Pin is Locked -->" + e.getMessageId());
				if (e.getMessageId() == PinException.PIN_LOCKED) {
					try {

						TestLog.debug("Number of tries left is --->"
								+ pinMgr.getTriesLeft(pinType));
						if (pinMgr.getTriesLeft(pinType) == 0) {

							TestLog.debug("Time left is --->"
									+ pinMgr.getTimeLeft(pinType));
							time_left = pinMgr.getTimeLeft(pinType);
							if (time_left != 0) {
								setResult(PASS);
							} else {
								setResult(FAIL);
							}
						} else {
							setResult(FAIL);
						}

					} catch (PinException e1) {
						TestLog.debug("Pin Exception -->" + e1.getMessageId());
						setResult(FAIL);
					}
				} else {
					setResult(FAIL);
				}

				break;
			}
		}

	}

	public void unInit() {

		TestLog.debug("Inside Testcase10:unInit()");
		pinMgr = null;
		tcp = null;

	}

}
