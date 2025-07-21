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

/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField,source,search language,max results,time limit,search string,SortCriteria,criteriaFlags. *
 * 2) start auto completed search by passing non matching string.                                         *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification received retrieve the first page,                            *
 *               wait for onGlobalSearchRetrieval.                                                        *
 * 5) after search retrieve page  success retrieve search result.                                         *      
 * 6) retrieve search result should success without any exception.                                        *                       
 * 7) pass the test case , if no exception raised.                                                        *                                                         
 *                                                                                                        *
 * ********************************************************************************************************/
public class AutoCompleteSearch14 extends TestCase implements
		AutoCompleteSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	AutoCompleteSearchResultList acsResultList = null;
	AutoCompleteSearchResultItem acsResult;
	private String searchLanguage;
	private int searchField;
	private int source;
	private TestCaseParam tcp;
	private String searchString;
	private boolean recordedSearch;
	private boolean status;
	private boolean getResultListCalledSucessFully;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("[AutoCompleteSearch14] Init Started");
			tcp = param;

			searchLanguage = ParameterExtractor.getStringParamValue(tcp,
					"searchLanguage");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			searchString = "abcd";
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_STALL_TIME);
			acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
			acsFilter.setSearchField(searchField);
			acsFilter.setSearchLanguage(searchLanguage);
			acsFilter.setSource(source);
			gsManager = GlobalSearchManager.getInstance();
			TestLog.info("[AutoCompleteSearch14] Init Ended: timeLimit: "
					+ AutoCompleteSearchSuite.AC_STALL_TIME + " maxResults: "
					+ AutoCompleteSearchSuite.AC_MAX_RESULT + " searchField: "
					+ searchField + " searchLanguage: " + searchLanguage
					+ " source: " + source + " searchString: " + searchString);
			status = true;
		} catch (Exception e) {
			TestLog.info("[AutoCompleteSearch14] Exception in init(): "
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
		if (status) {
			stall(AutoCompleteSearchSuite.AC_STALL_TIME);
		}

		return status;
	}

	public void execute() {
		TestLog.info("[AutoCompleteSearch14] Execute Started");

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

		stall(AutoCompleteSearchSuite.AC_STALL_TIME);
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
		TestLog.info("Error Status :" + status);
		AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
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
		source = -1;
		tcp = null;
		searchString = null;
	}

}
