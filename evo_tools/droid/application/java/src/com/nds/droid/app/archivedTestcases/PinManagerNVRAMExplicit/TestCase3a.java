package com.nds.droid.app.testcases.PinManagerNVRAMExplicit;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinException;

/** Changing a pin by passing valid pin & invalid pin type **/

public class TestCase3a extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private byte[] pin = new byte[4];
	private boolean old_pin = false;
	private int valid_pinType = -1;
	private int invalid_pinType = -1;
	private boolean status = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside TestCase3a: init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		try {
			valid_pinType = ParameterExtractor.getIntParamValue(tcp,
					"VALID_PINTYPE");
			TestLog.debug("Pin Type is -->" + valid_pinType);

			invalid_pinType = ParameterExtractor.getIntParamValue(tcp,
					"INVALID_PINTYPE");
			TestLog.debug("Invalid Pin Type is -->" + invalid_pinType);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
		}

		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase3a: execute()");

		try {

			pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN1"));
			pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN2"));
			pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN3"));
			pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN4"));

			old_pin = pinMgr.verify(pin, valid_pinType, true);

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

				pinMgr.change(pin, invalid_pinType);

			}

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

		TestLog.debug("Inside TestCase3a: uninit()");
		pinMgr = null;
		tcp = null;
	}
}
