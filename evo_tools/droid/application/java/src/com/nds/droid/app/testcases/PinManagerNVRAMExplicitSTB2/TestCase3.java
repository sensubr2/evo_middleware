package com.nds.droid.app.testcases.PinManagerNVRAMExplicitSTB2;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinException;

/** Changing a pin by passing valid pin & valid pin type **/

public class TestCase3 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private byte[] pin = new byte[4];
	private boolean old_pin = false;
	private boolean pinVerifier = false;
	private int pinType = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside TestCase3: init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		try {
			pinType = (byte) ParameterExtractor
					.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is -->" + pinType);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
		}

		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase3: execute()");

		try {

			pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN1"));
			pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN2"));
			pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN3"));
			pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN4"));

			old_pin = pinMgr.verify(pin, pinType, true);

			TestLog.debug("old Password is -->" + old_pin);

			if (old_pin) {
				pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"NEW_PIN1"));
				pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"NEW_PIN1"));
				pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"NEW_PIN1"));
				pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
						"NEW_PIN1"));

				pinMgr.change(pin, pinType);
				pinVerifier = pinMgr.verify(pin, pinType, true);

			}

		} catch (PinException e) {
			TestLog.debug("pinVerifier--->" + pinVerifier);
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

		TestLog.debug("Inside TestCase3: uninit()");
		pinMgr = null;
		tcp = null;
	}
}
