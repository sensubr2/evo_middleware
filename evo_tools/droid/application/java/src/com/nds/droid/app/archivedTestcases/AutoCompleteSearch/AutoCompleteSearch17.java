package com.nds.droid.app.testcases.AutoCompleteSearch;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;

/* 
 * Testcase to validate the available next characters. 
 */
public class AutoCompleteSearch17 extends TestCase implements
		AutoCompleteSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	private String searchLanguage;
	private int searchField;
	private int timeLimit;
	private int source;
	private int maxResults;
	private TestCaseParam tcp;
	private String searchString;
	private boolean status;
	private boolean searchCompleted;
	private AutoCompleteSearchResultList acsResultList;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("[AutoCompleteSearch17] Init Started");
			tcp = param;

/*			searchLanguage = ParameterExtractor.getStringParamValue(tcp,
					"searchLanguage");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			source = ParameterExtractor.getIntParamValue(tcp, "source");

			timeLimit = ParameterExtractor.getIntParamValue(tcp, "timeLimit");
			maxResults = ParameterExtractor.getIntParamValue(tcp, "maxResults");*/
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			acsFilter.setTimeLimit(10000);
			acsFilter.setMaxResults(10);
			acsFilter.setSearchField(SearchFields.TITLE);
			acsFilter.setSearchLanguage("eng");
			acsFilter.setSource(SourceType.VOD);
			
			acsFilter.setCatalogueId(7);
			acsFilter.setClassificationId(1139);
			acsFilter.enableNextCharSupport(true);
			searchString = "A";
			
			gsManager = GlobalSearchManager.getInstance();
			TestLog.info("[AutoCompleteSearch17] Init Ended: timeLimit: "
					+ timeLimit + " maxResults: " + maxResults
					+ " searchField: " + searchField + " searchLanguage: "
					+ searchLanguage + " source: " + source + " searchString: "
					+ searchString);
			status = true;
		} catch (Exception e) {
			TestLog.info("[AutoCompleteSearch17] Exception in init(): "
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
		TestLog.info("[AutoCompleteSearch17] Execute Started");
		if (searchCompleted) {
			TestLog.info("[AutoCompleteSearch17] PASS");
			setResult(PASS);
		} else {
			TestLog.info("[AutoCompleteSearch17] FAIL. Search not Initiated.");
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

		TestLog.info("[AutoCompleteSearch17] Execute Ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("SEARCH COMPLETED");
		searchCompleted = true;
		try {
			TestLog.info("onSearchStart: Getting auto complete result list");
			acsResultList = autoCompleteProvider.getSearchResultList();
			AutoCompleteSearchSuite.printAutoCompleteResultList(acsResultList);
			TestLog.info("onSearchStart: Getting next available characters.");
			String nextChars = autoCompleteProvider.getSuggestionLetters();
			AutoCompleteSearchSuite.printAutoCompleteNextChars(nextChars);
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException : NO results found"
					+ e.getMessageId());
		}
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("onSearchError: Search Error");
		TestLog.info("Error Status: " + status);

		switch (status) {
		case SearchStatus.FAILED:
			TestLog.info("onSearchError: Search FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("onSearchError: Search DISPOSE_FAILED");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("onSearchError: Search STOP_FAILED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("onSearchError: Search TIMEDOUT");
			break;
		}

		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {

		TestLog.info("onSearchDestroy: Search Session Destroyed");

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
		timeLimit = -1;
		source = -1;
		maxResults = -1;
		tcp = null;
		searchString = null;
		TestLog.info("unInit ends");
	}
}
