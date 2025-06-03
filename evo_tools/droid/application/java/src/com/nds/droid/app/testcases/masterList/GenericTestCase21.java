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
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/* Try calling PersistentStoreManager.rollBack() on read only ServiceList */

public class GenericTestCase21 extends TestCase {

	private EPGServiceListFilter epgServiceListFilter;
	private CompositeServiceFilter compositeServiceFilter;
	private boolean isAdded;
	private EPGServiceList epgServiceList;
	private int listSize;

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
				listSize = epgServiceList.size();
				TestLog.debug("Listsize is : " + listSize);

				PersistentStoreManager.getInstance().rollback(
						EPGServiceList.LIST_CATEGORY_GENERIC);

				setResult(FAIL);
				TestLog
						.debug("Rollback operation on read only list successfull : FAIL");

			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException : " + e.getMessage());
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
