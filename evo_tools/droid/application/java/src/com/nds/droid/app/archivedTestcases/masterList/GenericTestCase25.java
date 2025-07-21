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

/* Try to find the index from the list by passing invalid service */

public class GenericTestCase25 extends TestCase {

	private EPGServiceListFilter digitalTVEPGServiceListFilter;
	private EPGServiceListFilter digitalRadioPGServiceListFilter;
	private CompositeServiceFilter digitalTVCompositeFilter;
	private CompositeServiceFilter digitalRadioCompositeFilter;
	private EPGServiceList digitalTVList;
	private EPGServiceList digitalRadioList;
	private Service service;
	private int index;
	private boolean isAdded;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init()");

		digitalTVEPGServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug("Creating first EPGServiceListFilter");

		digitalRadioPGServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug("Creating first EPGServiceListFilter");

		try {
			ServiceQueryHelper
					.setEPGServiceListFilter(digitalTVEPGServiceListFilter);

			digitalTVEPGServiceListFilter
					.setDVBServiceTypeMask(EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK);
			TestLog.debug("Setting first filter with servicetypemask : "
					+ EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK);

			ServiceQueryHelper
					.setEPGServiceListFilter(digitalRadioPGServiceListFilter);

			digitalRadioPGServiceListFilter
					.setDVBServiceTypeMask(EPGServiceListFilter.SVC_TYPE_DIGITAL_RADIO_MASK);
			TestLog.debug("Setting second filter with servicetypemask : "
					+ EPGServiceListFilter.SVC_TYPE_DIGITAL_RADIO_MASK);

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
			return false;
		}

		digitalTVCompositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		digitalRadioCompositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		TestLog.debug("Created two compositefilters");

		TestLog.debug("Adding first filter to first composite filter");
		isAdded = digitalTVCompositeFilter.add(digitalTVEPGServiceListFilter);

		if (isAdded) {
			TestLog.debug("Adding second filter to second composite filter");
			digitalRadioCompositeFilter.add(digitalRadioPGServiceListFilter);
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

			digitalTVList = ServiceListFactory.getInstance()
					.getEPGServiceList(digitalTVCompositeFilter);
			digitalRadioList = ServiceListFactory.getInstance()
					.getEPGServiceList(digitalRadioCompositeFilter);
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException : " + e.getMessage());

		}

		if (digitalTVList != null && digitalRadioList != null) {

			TestLog.debug("first list size : " + digitalTVList.size());
			TestLog.debug("second list size : " + digitalRadioList.size());

			if (digitalTVList.size() > 0 && digitalRadioList.size() > 0) {

				for (int i = 0; i <= digitalRadioList.size() - 1; i++) {

					service = (Service) digitalRadioList.get(i);

					try {
						index = digitalTVList.findService(service);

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
		if (digitalTVList != null) {
			digitalTVList.destroy();
			digitalTVList = null;
		}
		if (digitalRadioList != null) {
			digitalRadioList.destroy();
			digitalRadioList = null;
		}

		digitalTVEPGServiceListFilter = null;
		digitalRadioPGServiceListFilter = null;
		digitalTVCompositeFilter = null;
		digitalRadioCompositeFilter = null;

		service = null;

	}

}
