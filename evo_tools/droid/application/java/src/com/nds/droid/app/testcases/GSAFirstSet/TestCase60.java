package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;

/* 
 * Stop  Auto Complete Search without starting   
 */
public class TestCase60 extends TestCase implements AutoCompleteSearchListener {

	private AutoCompleteSearchFilter acsFilter = null;
	private AutoCompleteSearchProvider acsProvider = null;
	private GlobalSearchManager gsManager = null;
	private boolean status;
	private boolean exceptionRaised;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("[TestCase60] Init Started");
			gsManager = GlobalSearchManager.getInstance();
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			status = true;
		} catch (Exception e) {
			TestLog
					.debug("[TestCase60] Exception in init(): "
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
			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException raised");
				status = false;
			}
		}

		return status;
	}

	public void execute() {
		TestLog.debug("[TestCase60] Execute Started");

		try {
			acsProvider.stopSearch();
		} catch (GlobalSearchException e1) {
			TestLog
					.debug("GlobalSearchException raised : while stoping search wihout staring it  ");
			exceptionRaised = true;
		}

		if (exceptionRaised) {
			TestLog.debug("[TestCase60] PASS");
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase60] FAIL. exception not  raised");
			setResult(FAIL);
		}

		TestLog.debug("[TestCase60] Execute Ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.debug("SEARCH COMPLETED");
		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.debug("TestCase FAIL:Search  Error");
		TestLog.debug("Error Status :" + status);
		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {

		TestLog.debug("TestCase :Search Destroyed");

		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.debug("TestCase :Search  Stop");

		/* Stop the wait timer. */
		stall(0);
	}

	public void unInit() {
		TestLog.debug("Uninit  start");
		acsFilter = null;
		acsProvider = null;
		gsManager = null;
		TestLog.debug("unInit ends");
	}
}
