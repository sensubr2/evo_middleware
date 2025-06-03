package com.nds.droid.app.testcases.masterList;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceQueryHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;

/* Create more than maximum number of epgservicelist of generic type */

public class GenericTestCase6 extends TestCase {

	private int max;
	private EPGServiceListFilter epgServiceListFilter;
	private CompositeServiceFilter compositeServiceFilter;
	private boolean isAdded;
	private EPGServiceList epgServiceList[];
	private int filterValue;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init() ");

		max = ParameterExtractor.getIntParamValue(param, "max");

		epgServiceList = new EPGServiceList[max + 1];

		TestLog.debug("Max number of servicelists : " + max);

		epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug("Created an instance of epgservicelistfilter");

		try {
			ServiceQueryHelper.setEPGServiceListFilter(epgServiceListFilter);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
			return false;
		}

		return true;
	}

	public void execute() {

		TestLog.debug("Inside execute() ");

		filterValue = EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK;

		for (int i = 0; i <= max; i++) {

			compositeServiceFilter = CompositeServiceFilter
					.getCompositeServiceFilter();
			TestLog.debug("Created an instance of compositeservicefilter");

			try {
				epgServiceListFilter.setDVBServiceTypeMask(filterValue);
				TestLog.debug("Set ServiceType value : " + filterValue);
				isAdded = compositeServiceFilter.add(epgServiceListFilter);

				if (!isAdded) {
					TestLog
							.debug("EpgServiceListfilter not added to compositeservicefilter");
					setResult(FAIL);
				}
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException : " + e.getMessage());
				setResult(FAIL);
				break;
			}

			try {
				epgServiceList[i] = ServiceListFactory.getInstance()
						.getEPGServiceList(compositeServiceFilter);
				TestLog.debug("Got epgServiceList " + (i + 1));
			} catch (ObjectNotCreatedException e) {
				TestLog.debug("OBjectNotCreatedException : " + e.getMessage());
				if (i == max) {
					TestLog.debug("More than " + max
							+ " EPGServiceListCreated : PASS");
					setResult(PASS);
					break;
				} else {
					TestLog.debug("Exception while creating " + (i + 1)
							+ "th EPGServicelist");
					setResult(FAIL);
					break;
				}
			}

			if (filterValue <= EPGServiceListFilter.SVC_TYPE_MPEG2_HD_DIGITAL_TV_MASk) {
				filterValue <<= 1;
			}

			else {
				TestLog.debug("All filter value used up");
				break;
			}

			compositeServiceFilter = null;

		}

	}

	public void unInit() {

		TestLog.debug("Inside uninit() ");

		for (int i = 0; i <= max; i++) {

			if (epgServiceList[i] != null)
				epgServiceList[i].destroy();

			epgServiceList[i] = null;

		}

		epgServiceList = null;

		epgServiceListFilter = null;

		compositeServiceFilter = null;

	}

}
