package com.nds.droid.app.testcases.AutoCompleteSearch;

import com.nds.droid.app.helper.ParameterExtractor;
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

/*after successful search if there is no result match and  query for auto complete result list  : exception should  not raise*/
public class AutoCompleteSearch16 extends TestCase implements
		AutoCompleteSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	AutoCompleteSearchResultList acsResultList = null;
	AutoCompleteSearchResultItem acsResult;
	private String searchLanguage;
	private int searchField;
	private int timeLimit;
	private int source;
	private int maxResults;
	private TestCaseParam tcp;
	private String searchString;
	private boolean recordedSearch;
	private boolean status;
	private boolean getResultListCalledSucessFully;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("[TestCase89a] Init Started");
			tcp = param;

			searchLanguage = ParameterExtractor.getStringParamValue(tcp,
					"searchLanguage");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			timeLimit = ParameterExtractor.getIntParamValue(tcp, "timeLimit");
			maxResults = ParameterExtractor.getIntParamValue(tcp, "maxResults");
			/*
			 * searchString = ParameterExtractor.getStringParamValue(tcp,
			 * "searchString");
			 */
			searchString = "abcd";
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			acsFilter.setTimeLimit(timeLimit);
			acsFilter.setMaxResults(maxResults);
			acsFilter.setSearchField(searchField);
			acsFilter.setSearchLanguage(searchLanguage);
			acsFilter.setSource(source);
			gsManager = GlobalSearchManager.getInstance();
			TestLog.info("[TestCase89a] Init Ended: timeLimit: " + timeLimit
					+ " maxResults: " + maxResults + " searchField: "
					+ searchField + " searchLanguage: " + searchLanguage
					+ " source: " + source + " searchString: " + searchString);
			status = true;
		} catch (Exception e) {
			TestLog
					.info("[TestCase89a] Exception in init(): "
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
			}

			catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException raised:while starting search"
								+ e.getMessageId());
				status = false;
			}
		}
		/* Start the timer only if the status == true. */
		/* Start the timer only if the status == true. */
		if (status) {
			stall(AutoCompleteSearchSuite.AC_STALL_TIME);
		}

		return status;
	}

	public void execute() {
		TestLog.info("[TestCase89a] Execute Started");

		if (getResultListCalledSucessFully) {
			setResult(PASS);
			TestLog.info("TestCase Pass:");
		} else {
			setResult(FAIL);
			TestLog.info("TestCase Fail: ");
		}

		try {
			acsProvider.dispose();
			TestLog.info("Search Stopped and Session disposed");
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}

		stall(AutoCompleteSearchSuite.SEARCH_STALL_TIME);
		TestLog.info("execute ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("SEARCH COMPLETED");

		try {
			acsResultList = autoCompleteProvider.getSearchResultList();
			getResultListCalledSucessFully = true;
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : NO results found"
					+ e.getMessageId());
			getResultListCalledSucessFully = false;
			recordedSearch = false;
		}
		stall(0);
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
		TestLog.info("Uninit start start");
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
	}

}
