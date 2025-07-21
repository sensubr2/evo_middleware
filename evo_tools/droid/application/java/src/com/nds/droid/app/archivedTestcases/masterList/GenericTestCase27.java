package com.nds.droid.app.testcases.masterList;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceQueryHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;

/* Try to find the index from the list by passing invalid servicelocator */

public class GenericTestCase27 extends TestCase {

	private EPGServiceListFilter firstEPGServiceListFilter;
	private EPGServiceListFilter secondEPGServiceListFilter;
	private CompositeServiceFilter firstCompositeFilter;
	private CompositeServiceFilter secondCompositeFilter;
	private EPGServiceList firstList;
	private EPGServiceList secondList;
	private Service service;
	private int index;
	private ServiceLocator serviceLocator;
	private boolean isAdded;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init()");

		firstEPGServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug("Creating first EPGServiceListFilter");

		secondEPGServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug("Creating first EPGServiceListFilter");

		try {
			ServiceQueryHelper
					.setEPGServiceListFilter(firstEPGServiceListFilter);

			firstEPGServiceListFilter
					.setDVBServiceTypeMask(EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK);
			TestLog.debug("Setting first filter with servicetypemask : "
					+ EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK);

			ServiceQueryHelper
					.setEPGServiceListFilter(secondEPGServiceListFilter);

			secondEPGServiceListFilter
					.setDVBServiceTypeMask(EPGServiceListFilter.SVC_TYPE_DIGITAL_RADIO_MASK);
			TestLog.debug("Setting second filter with servicetypemask : "
					+ EPGServiceListFilter.SVC_TYPE_DIGITAL_RADIO_MASK);

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
			return false;
		}

		firstCompositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		secondCompositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		TestLog.debug("Created two compositefilters");

		TestLog.debug("Adding first filter to first composite filter");
		isAdded = firstCompositeFilter.add(firstEPGServiceListFilter);

		if (isAdded) {
			TestLog.debug("Adding second filter to second composite filter");
			secondCompositeFilter.add(secondEPGServiceListFilter);
		}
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
			TestLog.debug("Creating first and second list");

			firstList = ServiceListFactory.getInstance().getEPGServiceList(
					firstCompositeFilter);
			secondList = ServiceListFactory.getInstance().getEPGServiceList(
					secondCompositeFilter);
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException : " + e.getMessage());

		}

		TestLog.debug("first list size : " + firstList.size());
		TestLog.debug("second list size : " + secondList.size());

		if (firstList != null && secondList != null) {

			if (firstList.size() > 0 && secondList.size() > 0) {

				for (int i = 0; i <= secondList.size() - 1; i++) {

					service = (Service) secondList.get(i);

					serviceLocator = service.getServiceLocator();

					try {
						index = firstList.findService(serviceLocator);

						if (index == JNI.ERROR) {
							TestLog.debug("Index value is : " + index);
							setResult(PASS);
						} else {
							TestLog.debug("Index value is : " + index);
							setResult(FAIL);
							break;
						}
					} catch (InvalidServiceException e) {
						TestLog.debug("InvalidServiceException : "
								+ e.getMessage());
						setResult(FAIL);
					}
				}
			} else {
				TestLog.debug("List size is not suffecient");
				setResult(FAIL);
			}

		}

	}

	public void unInit() {

		TestLog.debug("Inside uninit()");
		if (firstList != null) {
			firstList.destroy();
			firstList = null;
		}
		if (secondList != null) {
			secondList.destroy();
			secondList = null;
		}

		firstEPGServiceListFilter = null;
		secondEPGServiceListFilter = null;
		firstCompositeFilter = null;
		secondCompositeFilter = null;

		service = null;

	}

}