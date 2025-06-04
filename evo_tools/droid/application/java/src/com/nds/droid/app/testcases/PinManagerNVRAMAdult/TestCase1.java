package com.nds.droid.app.testcases.PinManagerNVRAMAdult;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;

/** Verify with valid Pin & valid pin type **/

public class TestCase1 extends TestCase {

	private PinManager pinMgr = null;
	private byte[] pin = new byte[4];
	private TestCaseParam tcp = null;
	private boolean status = false;
	private int pinType = -1;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase1:init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		return true;
	}

	public void execute() {
		TestLog.debug("Inside TestCase1:execute()");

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

			status = pinMgr.verify(pin, pinType, true);
			TestLog.debug("status is ---> " + status);
		}

		catch (PinException e) {
			TestLog.debug("status inside exp is ---> " + status);
			TestLog.debug("PinException--->" + e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
		}

		if (status) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {

		TestLog.debug("Inside TestCase1:uninit()");
		pinMgr = null;
		tcp = null;

	}

}
