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
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceCategory;

/* Create more than the maximum number of EPGServicelist */

public class GenericTestCase7 extends TestCase {

	private EPGServiceListFilter epgServiceListFilter[];
	private CompositeServiceFilter compositeServiceFilter[];
	private boolean isAdded;
	private int filterForBroadcasterNetwork;
	private int listSize;
	private int genericListSize;
	private int firstCounter = 1;
	private EPGServiceList[] epgServiceList;
	private boolean genreFilter;
	private int genreFilterValue = 1;
	private boolean blockFilter;
	private boolean firstFavouriteFilter;
	private boolean secondFavouriteFilter;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init()");

		listSize = ParameterExtractor.getIntParamValue(param, "maxlist");
		TestLog.debug("Max number of Lists supported : " + listSize);

		genericListSize = ParameterExtractor.getIntParamValue(param, "maxgenericlist");
		TestLog.debug("Max number of serviceFilters per list supported : "
				+ genericListSize);

		epgServiceListFilter = new EPGServiceListFilter[listSize + 1];

		compositeServiceFilter = new CompositeServiceFilter[listSize + 1];

		epgServiceList = new EPGServiceList[listSize + 1];

		filterForBroadcasterNetwork = EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK;

		for (int i = 0; i <= listSize; i++) {

			epgServiceListFilter[i] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			TestLog.debug("Creating an instance of EPGServiceListFilter : "
					+ (i + 1));
			try {

				if (firstCounter <= genericListSize) {
					ServiceQueryHelper
							.setEPGServiceListFilter(epgServiceListFilter[i]);

					epgServiceListFilter[i]
							.setDVBServiceTypeMask(filterForBroadcasterNetwork);

					TestLog
							.debug("Setting epgservicelistfilter with servicetype filter value : "
									+ filterForBroadcasterNetwork);
					firstCounter++;
					filterForBroadcasterNetwork <<= 1;

				}

				else if (!genreFilter) {

					genreFilter = true;

					ServiceQueryHelper
							.setEPGServiceListFilter(epgServiceListFilter[i]);

					epgServiceListFilter[i]
							.setServiceFilterServiceCategory(DVBServiceCategory
									.getDVBServiceCategory(genreFilterValue));

					TestLog
							.debug("Setting epgservicelistfilter with service category value : "
									+ genreFilterValue);

				}

				else if (!firstFavouriteFilter) {

					firstFavouriteFilter = true;
					ServiceQueryHelper
							.setEPGServiceListFilter(epgServiceListFilter[i]);

					epgServiceListFilter[i]
							.setUserID(DVBService.FAVOURITE_USER_ID_1);
					TestLog.debug("Created first favourite service filter");

				}

				else if (!secondFavouriteFilter) {

					secondFavouriteFilter = true;
					ServiceQueryHelper
							.setEPGServiceListFilter(epgServiceListFilter[i]);

					epgServiceListFilter[i]
							.setUserID(DVBService.FAVOURITE_USER_ID_2);
					TestLog.debug("Created second favourite service filter");

				}

				else if (!blockFilter) {

					blockFilter = true;
					ServiceQueryHelper
							.setEPGServiceListFilter(epgServiceListFilter[i]);

					epgServiceListFilter[i]
							.setBlock(EPGServiceListFilter.BLOCK);
					TestLog.debug("Created Blocked service filter");

				}

				compositeServiceFilter[i] = CompositeServiceFilter
						.getCompositeServiceFilter();

				isAdded = compositeServiceFilter[i]
						.add(epgServiceListFilter[i]);

				if (!isAdded) {
					TestLog
							.debug("Epgservicelistfilter not added to composite filter");
					return false;
				}

			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException : " + e.getMessage());
				return false;
			}

		}

		return true;
	}

	public void execute() {
		TestLog.debug("Inside execute()");

		for (int i = 0; i <= listSize; i++) {

			try {
				TestLog.debug("Creating " + (i + 1) + "th list");
				epgServiceList[i] = ServiceListFactory.getInstance()
						.getEPGServiceList(compositeServiceFilter[i]);
				if (epgServiceList[i] == null) {
					TestLog.debug("EpgserviceList not created");
					setResult(FAIL);
					break;
				}
			} catch (ObjectNotCreatedException e) {
				TestLog.debug("Object not created exception while creating "
						+ (i + 1) + "th list");
				if (i == listSize) {
					TestLog.debug("Testcase PASS");
					setResult(PASS);
				} else {
					TestLog.debug("TestCase failed");
					setResult(FAIL);
					break;
				}
			}

		}

	}

	public void unInit() {
		TestLog.debug("Inside uninit()");

		for (int i = 0; i <= listSize; i++) {
			if (epgServiceList[i] != null) {
				epgServiceList[i].destroy();
				epgServiceList[i] = null;

				compositeServiceFilter = null;
				epgServiceListFilter[i] = null;

			}
		}

	}
}
