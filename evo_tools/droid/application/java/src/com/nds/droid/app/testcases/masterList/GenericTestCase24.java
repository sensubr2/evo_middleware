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

/* Try to find the object from the list by passing valid index */

public class GenericTestCase24 extends TestCase {

	private EPGServiceListFilter epgServiceListFilter;
	private CompositeServiceFilter compositeServiceFilter;
	private EPGServiceList epgServiceList;
	private int listSize;
	private boolean isAdded;
	private Object object;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init()");

		epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();

		try {
			ServiceQueryHelper.setEPGServiceListFilter(epgServiceListFilter);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
			return false;
		}

		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();

		isAdded = compositeServiceFilter.add(epgServiceListFilter);

		if (!isAdded) {
			TestLog
					.debug("EPGServiecListfilter not added to compositeservicefilter");
			return false;
		}

		try {
			epgServiceList = ServiceListFactory.getInstance()
					.getEPGServiceList(compositeServiceFilter);
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException : " + e.getMessage());
			return false;
		}

		return true;
	}

	public void execute() {
		TestLog.debug("Inside execute()");

		if (epgServiceList != null) {
			try {
				listSize = epgServiceList.size();
				TestLog.debug("Listsize is : " + listSize);

				if (listSize > 0) {

					TestLog.debug("Get object from the list");
					object = epgServiceList.get(listSize - 1);

					if (object != null) {

						TestLog
								.debug("Object found for the given index : PASS");
						setResult(PASS);
					} else {
						TestLog.debug("Null object found : FAIL");
						setResult(FAIL);
					}
				}

				else {
					TestLog.debug("Listsize is zero");
					setResult(FAIL);
				}

			} catch (IndexOutOfBoundsException e) {
				TestLog.debug("IndexOutOfBoundsException : " + e.getMessage()
						+ ": FAIL");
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
