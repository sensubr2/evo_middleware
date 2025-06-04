package com.nds.droid.app.testcases.PinManagerCARD;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;

/** Checking for default password set pin type by passing valid pin type **/

public class TestCase6 extends TestCase {

	private PinManager pinMgr = null;
	private TestCaseParam tcp = null;
	boolean default_enable = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase6:init()");
		tcp = param;
		pinMgr = PinManager.getInstance();
		return true;
	}

	public void execute() {

		int pinType = -1;
		TestLog.debug("Inside TestCase6:execute()");
		try {
			pinType = ParameterExtractor.getIntParamValue(tcp, "PINTYPE");
			TestLog.debug("Pin Type is --->" + pinType);
			
			default_enable = pinMgr.isDefaultPasswordChanged(pinType);

		} catch (PinException e) {
			TestLog.debug("default_enable is --->" + default_enable);
			TestLog.debug("PinException--->" + e.getMessageId());
			if(e.getMessageId() == PinException.PIN_TYPE_NOT_SUPPORTED)
			{
				default_enable = true;
			}else{
				default_enable = false;
			}			
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
			default_enable = false;
		}

		if (default_enable) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog.debug("Inside TestCase6:uninit()");
		pinMgr = null;
		tcp = null;
	}

}
