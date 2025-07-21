package com.nds.droid.app.testcases.PinManagerNVRAMExplicit;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinException;

/** Changing a pin by passing invalid pin & invalid pin type **/

public class TestCase4a extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private byte[] pin = new byte[4];
	private boolean old_pin = false;
	private boolean pinVerifier = false;;
	private int pinType = -1;
	private boolean status = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase4a: init()");
		pinMgr = PinManager.getInstance();
		tcp = param;

		try {
			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is -->" + pinType);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
		}

		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase4a: execute()");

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

		} catch (PinException e) {

			TestLog.debug("old_pin ---> " + old_pin);

			TestLog.debug("Pin Message ID is --->" + e.getMessageId());

			if (old_pin == false) {

				if (e.getMessageId() == PinException.PIN_TYPE_NOT_SUPPORTED) {

					pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(
							tcp, "NEW_PIN1"));
					pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(
							tcp, "NEW_PIN2"));
					pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(
							tcp, "NEW_PIN3"));
					pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(
							tcp, "NEW_PIN4"));

					try {
						pinMgr.change(pin, pinType);
					} catch (PinException e1) {

						TestLog.debug("Message ID for PIN EXCEPTION e1 is --->"
								+ e1.getMessageId());
						if (e1.getMessageId() == PinException.PIN_TYPE_NOT_SUPPORTED) {
							status = true;
						}
					}
				}
			} else {
				status = false;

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
		TestLog.debug("Inside TestCase4a: uninit()");
		pinMgr = null;
		tcp = null;
	}
}
