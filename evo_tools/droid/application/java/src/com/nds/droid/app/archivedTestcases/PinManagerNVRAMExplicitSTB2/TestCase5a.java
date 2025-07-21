package com.nds.droid.app.testcases.PinManagerNVRAMExplicitSTB2;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;

/** Check whether card is locked or not by passing invalid pin type **/
public class TestCase5a extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	private boolean status = false;
	private byte[] pin = new byte[4];

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase5a:init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		return true;
	}

	public void execute() {

		int pinType = -1;
		TestLog.debug("Inside TestCase5a:execute()");

		try {

			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is ---->" + pinType);

			pin[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN1"));
			pin[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN2"));
			pin[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN3"));
			pin[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
					"PIN4"));

			status = pinMgr.isLocked(pinType);

		} catch (PinException e) {
			TestLog.debug("status ---> " + status);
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
		TestLog.debug("Inside TestCase5a:uninit()");
		pinMgr = null;
		tcp = null;

	}

}
