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
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;

/* Try to find the index from EPGServiceList with null Service object */

public class GenericTestCase8 extends TestCase {

	private EPGServiceListFilter epgServiceListFilter;
	private CompositeServiceFilter compositeServiceFilter;
	private boolean isAdded;
	private EPGServiceList epgServiceList;
	private Service service = null;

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
					.debug("EPGServiecListfilter not added to compositeservicefilter");
			return false;
		}
		return true;
	}

	public void execute() {

		TestLog.debug("Inside execute()");

		try {
			epgServiceList = ServiceListFactory.getInstance()
					.getEPGServiceList(compositeServiceFilter);
			TestLog.debug("Got epgserviceist");
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException " + e.getMessage());
			setResult(FAIL);
		}
		if (epgServiceList != null) {
			try {
				TestLog.debug("Find service index in the list");
				epgServiceList.findService(service);

				TestLog.debug("Index found for Service : " + service);
				setResult(FAIL);

			} catch (InvalidServiceException e) {
				TestLog.debug("InvalidServiceException : " + e.getMessage()
						+ ": PASS");
				setResult(PASS);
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
		service = null;

	}

}
