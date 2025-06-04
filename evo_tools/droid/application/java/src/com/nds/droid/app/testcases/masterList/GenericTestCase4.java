package com.nds.droid.app.testcases.masterList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.ServiceListFactory;

/* Try getting EPGServiceList with no instance of EPGServiceListFilter added to CompositeServiceListFilter */

public class GenericTestCase4 extends TestCase {

	private CompositeServiceFilter compositeServiceFilter;
	private EPGServiceList epgServiceList;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init()");

		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();

		TestLog.debug("Creating an instance of CompositeServiceFilter");

		return true;
	}

	public void execute() {

		TestLog.debug("Inside execute()");

		try {

			TestLog.debug("Creating EPGServiceList");
			epgServiceList = ServiceListFactory.getInstance()
					.getEPGServiceList(compositeServiceFilter);

			if (epgServiceList == null) {
				TestLog.debug("EPGServiceList not  created : PASS");
				setResult(PASS);
			}
		} catch (Exception e) {
			TestLog.debug("General Exception : " + e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {

		TestLog.debug("Inside execute()");

		if (epgServiceList != null) {
			epgServiceList.destroy();
			epgServiceList = null;

		}

		compositeServiceFilter = null;

	}

}
