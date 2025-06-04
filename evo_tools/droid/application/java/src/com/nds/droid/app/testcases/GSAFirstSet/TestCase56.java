package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;

/*create multiple session for auto complete searching  and get notification  */
public class TestCase56 extends TestCase implements AutoCompleteSearchListener {

	private AutoCompleteSearchFilter acsFilter = null;
	private AutoCompleteSearchProvider acsProvider1 = null;
	private AutoCompleteSearchProvider acsProvider2 = null;

	private GlobalSearchManager gsManager = null;
	private String searchLanguage;
	private int searchField;
	private int timeLimit;
	private int source;
	private String searchString;
	private int counter;
	private int counter1;
	private boolean status;
	private int maxNoOfSession = 2;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("init started");

			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			searchLanguage = ParameterExtractor.getStringParamValue(param,
					"searchLanguage");
			searchField = ParameterExtractor.getIntParamValue(param,
					"searchField");
			source = ParameterExtractor.getIntParamValue(param, "source");
			timeLimit = ParameterExtractor.getIntParamValue(param, "timeLimit");
			searchString = "sunil";

			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			acsFilter.setTimeLimit(timeLimit);
			acsFilter.setSearchField(searchField);
			acsFilter.setSearchLanguage(searchLanguage);
			acsFilter.setSource(source);
			gsManager = GlobalSearchManager.getInstance();
			acsProvider1 = gsManager.getAutoCompleteSearchProvider(acsFilter,
					this);
			acsProvider2 = gsManager.getAutoCompleteSearchProvider(acsFilter,
					this);

			status = true;
		} catch (Exception e) {
			TestLog.debug("Eception in init()");
			status = false;
		}
		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			try {
				acsProvider1.startSearch(searchString);
				TestLog.debug("Started 1st search");
				acsProvider2.startSearch(searchString);
				TestLog.debug("Started 2nd search");

				status = true;
			} catch (IllegalArgumentException e) {
				TestLog.debug("Exception raised");
				status = false;
			} catch (GlobalSearchException e) {
				TestLog
						.debug("GlobalSearchException raised: while search starting"
								+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status == true)
			stall(5000);

		TestLog.debug("init ended");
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
			acsProvider1.dispose();
			TestLog.debug("Disposed 1st search");
			acsProvider2.dispose();
			TestLog.debug("Disposed 2nd search");
			stall(5000);
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}

		TestLog.debug("execute ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.debug("TestCase onSearchStart " + status);

		counter++;

		if (counter == maxNoOfSession) {
			TestLog.debug("Got all start completed notification.");
			stall(0);
		} else
			stall(5000);
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		stall(0);
		TestLog.debug("TestCase FAIL:Search  Error " + status);

	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {

		counter1++;

		if (counter1 == maxNoOfSession) {
			TestLog.debug("Got all destroy completed notification.");
			stall(0);
		} else
			stall(5000);

		if (autoCompleteProvider == acsProvider1) {
			acsProvider1 = null;
		}
		if (autoCompleteProvider == acsProvider2) {
			acsProvider2 = null;
		}

		TestLog.debug("Search Destroyed");
	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.debug("TestCase FAIL:Search  Stop");
	}

	public void unInit() {
		TestLog.debug("Uninit start start");
		acsFilter = null;

		try {
			if (acsProvider1 != null) {
				acsProvider1.dispose();
				TestLog.debug("unInit: Disposed 1st search");
				acsProvider1 = null;
			}
			if (acsProvider2 != null) {
				acsProvider2.dispose();
				TestLog.debug("unInit: Disposed 2nd search");
				acsProvider2 = null;
			}

		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		gsManager = null;
		searchLanguage = null;
		TestLog.debug("unInit ends");
	}
}
