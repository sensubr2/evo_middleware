package com.nds.droid.app.testcases.PinManagerNVRAMAdult;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinStateChangeEvent;
import com.nds.epg.system.pin.PinStateChangeListener;
import com.nds.epg.system.pin.PinType;

/** Listener to check is INTERVAL_EXPIRED **/

public class TestCase11 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private int pinType = -1;
	private boolean pinVerifier = false;
	private byte[] pin = new byte[4];
	private boolean pinLocked = false;
	private PinStateChangeListenerImpl pinStateLis = null;
	private int maxTries;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside Testcase11:init()");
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
		TestLog.debug("Inside TestCase11:execute()");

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
				if (pinVerifier) {
					setResult(FAIL);
				} else {
					try {
						pinMgr.getTriesLeft(pinType);

					} catch (PinException e1) {
						TestLog.debug("Pin Exception -->" + e1.getMessageId());
					}
				}
				TestLog.debug("Pin is Locked -->" + e.getMessageId());

				pinLocked = true;
				break;
			}
		}

		try {
			if (pinLocked) {

				TestLog.debug("Is pin locked ??!! " + pinLocked);
				TestLog
						.debug("Time left is --->"
								+ pinMgr.getTimeLeft(pinType));
				pinMgr
						.addPinStateChangeListener(pinStateLis = new PinStateChangeListenerImpl());

				stall(((pinMgr.getTimeLeft(pinType)) * 60 * 1000));

			}

		} catch (PinException e2) {
			TestLog.debug("PinException at e2---> " + e2.getMessageId());
			setResult(FAIL);
		}

	}

	private class PinStateChangeListenerImpl implements PinStateChangeListener {

		public void pinStateChanged(int pinType, PinStateChangeEvent event) {
			TestLog.debug("Inside pin state change listener");
			if ((event.getPinType() == pinType)
					&& (event.getState() == PinStateChangeEvent.INTERVAL_EXPIRED))  {
				TestLog.debug("Interval Expired but pin is in locked state");

				setResult(PASS);
			}

		}

	}

	public void unInit() {

		TestLog.debug("Inside Testcase11:unInit()");
		pinMgr = null;
		tcp = null;

		pinMgr.removePinStateChangeListener(pinStateLis);

	}

}
