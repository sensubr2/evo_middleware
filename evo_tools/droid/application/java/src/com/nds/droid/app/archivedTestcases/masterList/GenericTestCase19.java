package com.nds.droid.app.testcases.masterList;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceQueryHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;

/* After calling destroy(), try using the same read only ServiceList */

public class GenericTestCase19 extends TestCase {

	private EPGServiceListFilter epgServiceListFilter;
	private CompositeServiceFilter compositeServiceFilter;
	private boolean isAdded;
	private EPGServiceList epgServiceList;
	private int listSizeBeforeDestroy;
	private int listSizeAfterDestroy;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside init() ");

		epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug("Created an instance of epgservicelistfilter");

		try {
			ServiceQueryHelper.setEPGServiceListFilter(epgServiceListFilter);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
			return false;
		}

		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		TestLog.debug("Created an instance of compositeservicefilter");

		isAdded = compositeServiceFilter.add(epgServiceListFilter);

		if (!isAdded) {
			TestLog
					.debug("EPGServiecListfilter not added to ompositeservicefilter");
			return false;
		}
		return true;
	}

	public void execute() {
		TestLog.debug("Inside execute()");

		try {
			epgServiceList = ServiceListFactory.getInstance()
					.getEPGServiceList(compositeServiceFilter);
			TestLog.debug("Got epgservicelist");
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException " + e.getMessage());
			setResult(FAIL);
		}
		if (epgServiceList != null) {
			try {
				listSizeBeforeDestroy = epgServiceList.size();
				TestLog.debug("Listsize is : " + listSizeBeforeDestroy);

				if (listSizeBeforeDestroy > 0) {

					TestLog.debug("Calling Destroy");
					epgServiceList.destroy();

					TestLog
							.debug("Calling size on destroyed epgservicelist object");

					listSizeAfterDestroy = epgServiceList.size();
					TestLog.debug("List size is : " + listSizeAfterDestroy);

					if (listSizeAfterDestroy == 0) {
						TestLog.debug("List size is zero : PASS");
						setResult(PASS);
					}

					else {
						TestLog.debug("List size not zero : FAIL");
						setResult(FAIL);
					}

				} else {
					TestLog.debug("List size is zero : FAIL");
					setResult(FAIL);
				}

			} catch (Exception e) {
				TestLog.debug("Exception : " + e.getMessage());
				setResult(FAIL);
			}
		}

	}

	public void unInit() {

		TestLog.debug("Inside uninit()");

		if (epgServiceList != null) {
			epgServiceList.destroy();
			epgServiceList = null;
		}

		epgServiceListFilter = null;
		compositeServiceFilter = null;

	}

}
