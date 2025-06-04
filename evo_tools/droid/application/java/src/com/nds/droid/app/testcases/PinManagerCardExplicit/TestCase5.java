package com.nds.droid.app.testcases.PinManagerCardExplicit;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinException;

/** Check whether card is locked or not by passing valid pin type **/

public class TestCase5 extends TestCase {

	private PinManager pinMgr = null;
	private byte[] pin = new byte[4];
	private TestCaseParam tcp = null;
	private boolean pinVerifier = false;
	private int tries;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("InsideTestCase5:init()");
		pinMgr = PinManager.getInstance();
		tcp = param;
		return true;
	}

	public void execute() {
		TestLog.debug("Inside TestCase5:execute()");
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
			TestLog.debug("Pin Verifier is --->"+ pinVerifier );

		} catch (PinException e) {
			TestLog.debug("PinException--->" + e.getMessageId());

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException-->" + e.getMessage());
		}

		if (pinVerifier) {
			setResult(FAIL);
		} else {

			try {
				tries = pinMgr.getTriesLeft(pinType);
			} catch (PinException e1) {
				TestLog.debug("Pin exception at e1 --->" + e1.getMessageId());
				if (e1.getMessageId() == PinException.PIN_LOCK_NOT_SUPPORTED) {
					try {
						status = pinMgr.isLocked(pinType);
					} catch (PinException e2) {
						TestLog.debug("PinException at e2 ---> "
								+ e2.getMessageId());
						if (e2.getMessageId() == PinException.PIN_LOCK_NOT_SUPPORTED) {
							setResult(PASS);
						} else {
							setResult(FAIL);
						}

					}
				} else {
					setResult(FAIL);
				}

			}

		}
	}

	public void unInit() {
		TestLog.debug("Inside TestCase5:uninit()");
		pinMgr = null;
		tcp = null;

	}

}
