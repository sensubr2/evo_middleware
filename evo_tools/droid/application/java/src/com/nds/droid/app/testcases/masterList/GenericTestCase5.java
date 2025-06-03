package com.nds.droid.app.testcases.masterList;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.servicequery.ServiceListFactory;

/* Try getting EPGServiceList with null object */

public class GenericTestCase5 extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init()");

		return true;

	}

	public void execute() {

		TestLog.debug("Inside execute()");

		try {
			ServiceListFactory.getInstance().getEPGServiceList(null);

			TestLog
					.debug("Got epgserviceList with null compositefilter : FAIL");
			setResult(FAIL);

		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException : " + e.getMessage());
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException : " + e.getMessage());
			setResult(PASS);
		}

	}

	public void unInit() {

		TestLog.debug("Inside uninit()");

	}

}
