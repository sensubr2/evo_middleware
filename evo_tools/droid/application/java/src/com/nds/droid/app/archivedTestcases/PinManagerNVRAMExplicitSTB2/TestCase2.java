package com.nds.droid.app.testcases.PinManagerNVRAMExplicitSTB2;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinException;

/** Verify with invalid Pin & valid pin type **/

public class TestCase2 extends TestCase {

	private PinManager pinMgr = null;
	private byte[] pin = new byte[4];
	private TestCaseParam tcp = null;
	private boolean pinVerifier = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase2:init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		return true;
	}

	public void execute() {
		TestLog.debug("Inside TestCase2:execute()");
		int pinType = -1;

		try {

			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is --->" + pinType);

			pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN1"));
			pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN2"));
			pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN3"));
			pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN4"));

			pinVerifier = pinMgr.verify(pin, pinType, true);
			TestLog.debug("pinVerifier--->" + pinVerifier);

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
		TestLog.debug("Inside TestCase2:uninit()");
		pinMgr = null;
		tcp = null;

	}

}
