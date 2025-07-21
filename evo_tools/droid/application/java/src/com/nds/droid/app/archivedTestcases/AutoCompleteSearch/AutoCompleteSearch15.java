package com.nds.droid.app.testcases.AutoCompleteSearch;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.testcases.AutoCompleteSearch.AutoCompleteSearchSuite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchResultItem;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;

/**********************************************************************************************************
 * 1) set following filters:  SearchField,source,search language,max
 * results,time limit,search string,SortCriteria,criteriaFlags. 
 * 2) start first auto completed search by passing valid string. 
 * 3) check for search complete notification received. 
 * 4) if SearchStatus.COMPLETED notification, start second auto completed search by passing valid string, wait for
 * SearchStatus.COMPLETED 
 * 5) check for search complete notification received.
 * 6) retrieve second search result. 
 * 7) pass the test case , if second retrieve search result is success. 
 * * ********************************************************************************************************/
public class AutoCompleteSearch15 extends TestCase implements
		AutoCompleteSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	private String searchLanguage;
	private int searchField;
	private int source;
	private TestCaseParam tcp;
	private String searchString;
	private boolean status;
	private String newSearchString;
	private AutoCompleteSearchResultList acsResultList;
	private AutoCompleteSearchResultItem acsResult;
	private int counter;
	private boolean secondTimeSearched;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("[AutoCompleteSearch15] Init Started");
			tcp = param;

			searchString = AutoCompleteSearchSuite.AC_FIRST_SEARCH_STRING;

			newSearchString = AutoCompleteSearchSuite.AC_SECOND_SEARCH_STRING;
			searchLanguage = ParameterExtractor.getStringParamValue(tcp,
					"searchLanguage");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			source = ParameterExtractor.getIntParamValue(tcp, "source");

			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_TIME_LIMIT);
			acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
			acsFilter.setSearchField(searchField);
			acsFilter.setSearchLanguage(searchLanguage);
			acsFilter.setSource(source);
			gsManager = GlobalSearchManager.getInstance();
			TestLog.info("[AutoCompleteSearch15] Init Ended: timeLimit: "
					+ AutoCompleteSearchSuite.AC_TIME_LIMIT + " maxResults: "
					+ AutoCompleteSearchSuite.AC_MAX_RESULT + " searchField: "
					+ searchField + " searchLanguage: " + searchLanguage
					+ " source: " + source + " searchString: " + searchString);
			status = true;
		} catch (Exception e) {
			TestLog.info("[AutoCompleteSearch15] Exception in init(): "
					+ e.getMessage());
			status = false;
		}
		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			try {
				acsProvider = gsManager.getAutoCompleteSearchProvider(
						acsFilter, this);
				// 1st time search starting
				acsProvider.startSearch(searchString);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException raised");
				status = false;
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException: startSearch(): "
						+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status) {
			stall(AutoCompleteSearchSuite.AC_STALL_TIME);
		}

		return status;
	}

	public void execute() {
		TestLog.info("[AutoCompleteSearch15] Execute Started");
		if (!secondTimeSearched && counter == 2) {
			if (acsResult != null) {

				String resultSearchString = acsResult.getAutoCompletedString();

				boolean stringEqual = AutoCompleteSearchSuite
						.compareSearchString(newSearchString,
								resultSearchString);
				TestLog.info("stringEqual " + stringEqual);
				if (stringEqual) {
					TestLog.info("[AutoCompleteSearch15] PASS");
					setResult(PASS);
				} else {
					TestLog
							.info("[AutoCompleteSearch15] FAIL. : as it not matching with new Search String "
									+ newSearchString
									+ " but actual is  "
									+ acsResult.getAutoCompletedString());
					setResult(FAIL);
				}
			} else {
				TestLog
						.info("[AutoCompleteSearch15] FAIL. : as it results  i.e acsResult is null ");
				setResult(FAIL);
			}
		} else {
			TestLog
					.info("[AutoCompleteSearch15] FAIL. Search Not started twice ");
			setResult(FAIL);
		}

		/* Dispose the session as its no more in use. */
		try {
			acsProvider.dispose();
			stall(AutoCompleteSearchSuite.AC_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException: dispose(): "
					+ e.getMessageId());
		}

		TestLog.info("[AutoCompleteSearch15] Execute Ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("onSearchStart callback status " + status);
		TestLog.info("counter " + counter);
		counter++;
		if (counter == 1) {
			try {
				// 2nd time search started
				acsProvider.startSearch(newSearchString);
				secondTimeSearched = true;
				stall(AutoCompleteSearchSuite.AC_STALL_TIME);

			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException: startSearch(): "
						+ e.getMessageId());
			}
		}

		if (counter == 2) {
			secondTimeSearched = false;
			try {
				acsResultList = autoCompleteProvider.getSearchResultList();
				acsResult = (AutoCompleteSearchResultItem) acsResultList
						.getCurrentElement();

			} catch (GlobalSearchException e) {

			}
		}

	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("TestCase FAIL:Search  Error");
		TestLog.info("Error Status :" + status);

		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {

		TestLog.info("TestCase :Search Destroyed");

		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("TestCase :Search  Stop");

		/* Stop the wait timer. */
		stall(0);
	}

	public void unInit() {
		TestLog.info("Uninit  start");
		acsFilter = null;
		acsProvider = null;
		gsManager = null;
		searchLanguage = null;
		searchField = -1;
		source = -1;
		tcp = null;
		searchString = null;
		TestLog.info("unInit ends");
	}
}
