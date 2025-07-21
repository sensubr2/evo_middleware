package com.nds.droid.app.testcases.GlobalSearch;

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

/* start global search with null  value */
public class GlobalSearch2 extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;
	SortCriteria sortCriteria = null;
	GlobalSearchProvider gsProvider = null;
	GlobalSearchManager gsManager = null;
	private String searchString;
	private int source;
	private String languageCode;
	private int searchField;
	private int sortType;
	private int order;
	private TestCaseParam tcp;
	private boolean status;
	private boolean searchStarted;

	private boolean searchCompleted;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Init started");
		try {
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			searchString = null;
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			languageCode = ParameterExtractor.getStringParamValue(tcp,
					"languageCode");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");
			order = ParameterExtractor.getIntParamValue(tcp, "order");
			gsFilter.setSearchField(searchField);
			gsFilter.setSearchLanguage(languageCode);
			gsFilter.setSource(GSAContantsforTestcases.SOURCE_VOD);
			gsFilter.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
			gsFilter.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);
			try {
				gsFilter.setSearchString(searchString);
			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException() is thrown while setString().");
			}
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(order);
			sortCriteria.setType(sortType);
			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
		} catch (Exception e) {
			TestLog.info("Exception in init(): " + e.getMessage());
			status = false;
		}
		if (status) {
			try {
				gsProvider.startSearch();
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}

		if (status) {
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		}

		return status;
	}

	public void execute() {
		TestLog.info("Execute started");
		if (searchStarted) {
			TestLog.info("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.info("TestCase FAIL");
			setResult(FAIL);
		}

		if (searchStarted) {
			if (!searchCompleted) {
				TestLog
						.info("Search is not completed. Hence stopping the search.");
				try {
					gsProvider.stopSearch();

					/* Wait for the stop to get completed. */
					stall(GlobalSearchSuite.SEARCH_STALL_TIME);
				} catch (GlobalSearchException e1) {
					TestLog
							.info("GlobalSearchException raised: while search stop "
									+ e1.getMessageId());
				}

			} else {
				/* destroy the search session as it is of no more in use. */
				try {
					gsProvider.dispose();
					stall(GlobalSearchSuite.SEARCH_STALL_TIME);
				} catch (GlobalSearchException e1) {
					TestLog
							.info("GlobalSearchException raised: while search disposing"
									+ e1.getMessageId());
				}
			}
		}

		TestLog.info("Execute ended");
	}

	public void unInit() {

		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback");
		GlobalSearchSuite.printGlobalSearchErroStatus(status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback");
		stall(0);

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStart : callback " + status);

		if (status == SearchStatus.INITIATED) {
			TestLog.info("SEARCH INITIATED");
			searchStarted = true;
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} else if (status == SearchStatus.IN_PROGRESS) {

			TestLog.info("SEARCH IN_PROGRESS");
			searchStarted = true;
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} else if (status == SearchStatus.COMPLETED) {
			searchCompleted = true;
			TestLog.info("SEARCH COMPLETED");
			searchStarted = true;
			stall(0);
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info("SEARCH STOP_SUCCESS");
		TestLog.info("onGlobalSearchStop : callback " + status);

		/* destroy the search session as it is of no more in use. */
		try {
			globalSearchProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e1) {
			TestLog.info("GlobalSearchException raised: while search disposing"
					+ e1.getMessageId());
		}
	}

}
