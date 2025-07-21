package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.si.event.EventCategory;

/* create multiple session for global searching  and get notification */
public class TestCase57 extends TestCase implements GlobalSearchListener {

	private GlobalSearchManager gsManeger = null;
	private GlobalSearchProvider gsProvider1 = null;
	private GlobalSearchProvider gsProvider2 = null;
	private GlobalSearchProvider gsProvider3 = null;

	private GlobalSearchFilter gsFilter = null;
	private SortCriteria sortCriteria = null;

	private int searchField;
	private int source;
	private String searchString;
	private int maxEventNumber;
	private int order;
	private int sortType;
	private int timeLimit;

	private long criteriaFlags;
	private int counter;
	private boolean status;
	private EventCategory evtCategory;
	private int maxNoOfSession = 3;
	private int counter1;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {

			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			evtCategory = DVBEventCategory.getDVBEventCategory(
					DVBEventCategory.CATEGORY_MOVIE_DRAM,
					DVBEventCategory.CATEGORY_NONE);
			searchField = ParameterExtractor.getIntParamValue(param,
					"searchField");
			source = ParameterExtractor.getIntParamValue(param, "source");
			searchString = ParameterExtractor.getStringParamValue(param,
					"searchString");
			maxEventNumber = 10;
			timeLimit = 0;
			criteriaFlags = ParameterExtractor.getIntParamValue(param,
					"criteriaFlags");
			order = ParameterExtractor.getIntParamValue(param, "order");
			sortType = ParameterExtractor.getIntParamValue(param, "sortType");

			gsFilter.setMaxResults(maxEventNumber);
			gsFilter.setCategory(evtCategory);
			gsFilter.setSearchField(searchField);
			gsFilter.setSource(source);
			gsFilter.setSearchString(searchString);
			gsFilter.setTimeLimit(timeLimit);
			gsFilter.setCriteriaFlags(criteriaFlags);

			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(order);
			sortCriteria.setType(sortType);
			gsManeger = GlobalSearchManager.getInstance();
			gsProvider1 = gsManeger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			gsProvider2 = gsManeger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			gsProvider3 = gsManeger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception in init()");
			status = false;
		}
		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */

		if (status) {
			try {
				gsProvider1.startSearch();
				TestLog.debug("Started 1st search");
				gsProvider2.startSearch();
				TestLog.debug("Started 2nd search");
				gsProvider3.startSearch();
				TestLog.debug("Started 3rd search");
				status = true;
			} catch (GlobalSearchException e) {
				TestLog
						.debug("GlobalSearchException : exception while starting search");
				status = false;
			}
		}
		/* Start the timer only if the status == true. */
		if (status == true)
			stall(10000);
		return status;
	}

	public void execute() {
		TestLog.debug("execute started");
		TestLog.debug(" counter " + counter);
		TestLog.debug(" maxNoOfSession " + maxNoOfSession);
		if (counter == maxNoOfSession) {
			setResult(PASS);
			TestLog.debug("Test case :PASS");
		} else {
			setResult(FAIL);
			TestLog.debug("Test case :FAIL");
		}

		try {
			gsProvider1.dispose();
			gsProvider2.dispose();
			gsProvider3.dispose();

			stall(10000);
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.debug("execute ends");
	}

	public void unInit() {

		TestLog.debug("Un init start");
		try {
			if (gsProvider1 != null) {
				gsProvider1.dispose();
				TestLog.debug("unInit: Disposed 1st search");
				gsProvider1 = null;
			}
			if (gsProvider2 != null) {
				gsProvider2.dispose();
				TestLog.debug("unInit: Disposed 2nd search");
				gsProvider2 = null;
			}
			if (gsProvider3 != null) {
				gsProvider3.dispose();
				TestLog.debug("unInit: Disposed 3rd search");
				gsProvider3 = null;
			}
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		gsManeger = null;
		gsFilter = null;
		sortCriteria = null;

		TestLog.debug("Un init ends");

	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose");
		counter1++;

		if (counter1 == maxNoOfSession) {
			TestLog.debug("Got all destroy completed notification.");
			stall(0);
		} else
			stall(5000);

		if (globalSearchProvider == gsProvider1) {
			gsProvider1 = null;
		}
		if (globalSearchProvider == gsProvider2) {
			gsProvider2 = null;
		}
		if (globalSearchProvider == gsProvider3) {
			gsProvider3 = null;
		}

		TestLog.debug("Search session Destroyed");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchError");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("onGlobalSearchRetrieval");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStart" + status);

		if (status == SearchStatus.COMPLETED) {
			TestLog.debug("onGlobalSearchStart : Serach Status is COMPLETED");
			counter++;

			if (counter == maxNoOfSession) {
				TestLog.debug("Got all start completed notification.");
				stall(0);
			} else
				stall(10000);
		} else
			stall(10000);
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStop");
	}
}
