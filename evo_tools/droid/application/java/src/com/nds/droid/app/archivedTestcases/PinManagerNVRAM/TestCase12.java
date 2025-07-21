package com.nds.droid.app.testcases.PinManagerNVRAM;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinStateChangeEvent;
import com.nds.epg.system.pin.PinStateChangeListener;
import com.nds.epg.system.pin.PinType;

/** Listener to check whether Pin UNLOCKED **/

public class TestCase12 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private int pinType;
	private boolean pinVerifier = false;
	private byte[] pin = new byte[4];
	private boolean pinLocked = false;
	private PinStateChangeListenerImpl pinStateLis = null;
	private int maxTries;
	private boolean verify_status;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside Testcase12:init()");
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

		TestLog.debug("Inside TestCase12:execute()");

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

				TestLog.debug("pinVerifier is --->" + pinVerifier);

				if (pinVerifier) {
					setResult(FAIL);
				} else {
					pinMgr.getTriesLeft(pinType);

				}
				tries++;

			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException-->" + e.getMessage());
				setResult(FAIL);
			} catch (PinException e) {
				TestLog.debug("Pin is Locked at e -->" + e.getMessageId());
				if (e.getMessageId() == PinException.PIN_LOCKED) {
					pinLocked = true;
					try {
						stall(((pinMgr.getTimeLeft(pinType)) * 60 * 1000));

					} catch (PinException e1) {
						TestLog.debug("Pin is Locked at e1 -->"
								+ e.getMessageId());
					}
				} else {
					setResult(FAIL);
				}
				break;
			}
		}
		if (pinLocked) {

			TestLog.debug("Rigistering pin state change listener");
			pinMgr
					.addPinStateChangeListener(pinStateLis = new PinStateChangeListenerImpl());
		}

	}

	private class PinStateChangeListenerImpl implements PinStateChangeListener {

		public void pinStateChanged(int pinType, PinStateChangeEvent event) {

			if ((event.getPinType() == pinType)
					&& (event.getState() == PinStateChangeEvent.UNLOCKED)) {

				TestLog.debug("Pin state is changed from locked to unlocked");

				try {
					pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(
							tcp, "NEWPIN1"));
					pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(
							tcp, "NEWPIN2"));
					pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(
							tcp, "NEWPIN3"));
					pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(
							tcp, "NEWPIN4"));

					verify_status = pinMgr.verify(pin, pinType, true);

				} catch (PinException e) {
					TestLog.debug("Pin Exception --->" + e.getMessageId());
					setResult(FAIL);
				}

				if (verify_status) {
					setResult(PASS);
				} else {
					setResult(FAIL);
				}
			}

		}
	}

	public void unInit() {

		TestLog.debug("Inside Testcase12:unInit()");
		pinMgr = null;
		tcp = null;

		pinMgr.removePinStateChangeListener(pinStateLis);

	}
}
