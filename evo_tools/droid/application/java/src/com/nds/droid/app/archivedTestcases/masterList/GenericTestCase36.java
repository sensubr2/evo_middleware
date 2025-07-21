package com.nds.droid.app.testcases.masterList;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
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

/* Set start and end channel number and search for valid channel */

public class GenericTestCase36 extends TestCase {

	private EPGServiceListFilter epgServiceListFilter;
	private CompositeServiceFilter compositeFilter;
	private EPGServiceList epgServiceList;
	private boolean isAdded;
	private TestCaseParam tcp;
	private int index;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init()");

		tcp = param;

		epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug("Creating EPGServiceListFilter");

		try {
			ServiceQueryHelper.setEPGServiceListFilter(epgServiceListFilter);

			epgServiceListFilter
					.setDVBServiceTypeMask(EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK);
			TestLog.debug("Setting first filter with servicetypemask : "
					+ EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK);

			epgServiceListFilter
					.setServiceFilterStartChannelNumber(ParameterExtractor
							.getIntParamValue(tcp, "startChannelNumber"));

			TestLog.debug("Start channel number is : "
					+ ParameterExtractor.getIntParamValue(tcp,
							"startChannelNumber"));

			epgServiceListFilter
					.setServiceFilterEndChannelNumber(ParameterExtractor
							.getIntParamValue(tcp, "endChannelNumber"));

			TestLog.debug("End channel number is : "
					+ ParameterExtractor.getIntParamValue(tcp,
							"endChannelNumber"));

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
			return false;
		}

		compositeFilter = CompositeServiceFilter.getCompositeServiceFilter();

		TestLog.debug("Adding epgservicefilter to composite filter");
		isAdded = compositeFilter.add(epgServiceListFilter);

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
			TestLog.debug("Creating list");

			epgServiceList = ServiceListFactory.getInstance()
					.getEPGServiceList(compositeFilter);

		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException : " + e.getMessage());

		}

		if (epgServiceList != null) {

			TestLog.debug("list size : " + epgServiceList.size());

			if (epgServiceList.size() > 0) {

				TestLog.debug("Channel number to be searched : "
						+ ParameterExtractor.getIntParamValue(tcp,
								"channelNumber"));

				index = epgServiceList.findService(ParameterExtractor
						.getIntParamValue(tcp, "channelNumber"));
				if (index != JNI.ERROR) {
					TestLog.debug("Index got from the list : " + index);
					setResult(PASS);
				} else {
					TestLog.debug("Index got from the list : " + index);
					setResult(FAIL);
				}

			} else {
				TestLog.debug("List size is not suffecient");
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
		compositeFilter = null;
		tcp = null;

	}

}