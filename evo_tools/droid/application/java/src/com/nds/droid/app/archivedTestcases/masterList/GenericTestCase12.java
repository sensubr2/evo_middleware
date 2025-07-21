package com.nds.droid.app.testcases.masterList;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.app.helper.ServiceQueryHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.DVBService;

/* Try to add a service at a given index in the read only ServiceList */

public class GenericTestCase12 extends TestCase {

	private EPGServiceListFilter epgServiceListFilter;
	private CompositeServiceFilter compositeServiceFilter;
	private boolean isAdded;
	private EPGServiceList epgServiceList;
	private int listSize;
	private DVBService service;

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
			TestLog.debug("Got epgserviceist");
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException " + e.getMessage());
			setResult(FAIL);
		}
		if (epgServiceList != null) {
			try {
				listSize = epgServiceList.size();
				TestLog.debug("Listsize is : " + listSize);

				if (listSize > 0) {

					service = (DVBService) epgServiceList.get(0);

					TestLog.debug("Adding a service at index 0 to the list");
					epgServiceList.add(0, service);

					setResult(FAIL);
					TestLog
							.debug("Add operation on read only list successfull : FAIL");
				} else {
					TestLog.debug("List size is zero : FAIL");
					setResult(FAIL);
				}

			} catch (OperationNotSupportedException e) {
				TestLog.debug("OperationNotSupportedException : "
						+ e.getMessage());
				setResult(PASS);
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
