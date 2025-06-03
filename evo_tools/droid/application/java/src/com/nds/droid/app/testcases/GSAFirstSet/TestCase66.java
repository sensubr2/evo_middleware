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
import com.nds.epg.globalsearch.SortCriteria;

/* Without  starting  global search : call  expand result  :  with invalid collapseId and source */
public class TestCase66 extends TestCase implements GlobalSearchListener {

	private GlobalSearchFilter gsFilter = null;

	private SortCriteria sortCriteria = null;

	private GlobalSearchProvider gsProvider = null;

	private GlobalSearchManager gsManager = null;

	private boolean status = false;

	private boolean exceptionRaised;

	private String collapseId;

	private int source;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Init started");
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			/* Sort Filter. */
			sortCriteria = new SortCriteria();
			gsManager = GlobalSearchManager.getInstance();
			collapseId = ParameterExtractor.getStringParamValue(param,
					"collapseId");
			source = ParameterExtractor.getIntParamValue(param, "source");

			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception raised in init()");
			status = false;
		}

		TestLog.debug("init ended");
		return status;
	}

	public void execute() {

		TestLog.debug("Execute started");

		try {
			TestLog.debug("retrive page called");
			gsProvider.expandResults(collapseId, source);
		} catch (IllegalArgumentException e1) {
			TestLog.debug("IllegalArgumentException : while retrive  page   ");
			exceptionRaised = true;
		} catch (GlobalSearchException e1) {
			TestLog.debug("GlobalSearchException : while retrive page "
					+ e1.getMessageId());

		}

		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase FAIL");
			setResult(FAIL);
		}

		TestLog.debug("Execute ended");
	}

	public void unInit() {
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchError : callback");
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("onGlobalSearchRetrieval : callback");
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStart : callback");
		stall(0);
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStop : callback");
	}

}
