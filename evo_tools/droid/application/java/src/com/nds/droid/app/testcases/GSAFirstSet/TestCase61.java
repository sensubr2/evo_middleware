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

/* stop global search without starting search */
public class TestCase61 extends TestCase implements GlobalSearchListener {

	private GlobalSearchFilter gsFilter = null;
	private SortCriteria sortCriteria = null;
	private GlobalSearchProvider gsProvider = null;
	private GlobalSearchManager gsManager = null;

	private int sortType;
	private int order;
	private boolean status;
	private boolean exceptionRaised;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Init started");
			order = ParameterExtractor.getIntParamValue(param, "order");
			sortType = ParameterExtractor.getIntParamValue(param, "sortType");
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(order);
			sortCriteria.setType(sortType);
			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception in init()");
			status = false;
		}

		TestLog.debug("Init Ended");
		return status;

	}

	public void execute() {
		TestLog.debug("Execute started");
		try {
			gsProvider.stopSearch();
		} catch (GlobalSearchException e1) {
			TestLog
					.debug("GlobalSearchException raised : while stoping search wihout staring it  ");
			exceptionRaised = true;
		}

		if (exceptionRaised) {
			TestLog.debug("[TestCase61] PASS");
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase61] FAIL. exception not Raised.");
			setResult(FAIL);
		}
		TestLog.debug("Execute ended");
	}

	public void unInit() {
		TestLog.debug("Uninit started");
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
		TestLog.debug("Uninit ended");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchError : callback: status: " + status);

	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("onGlobalSearchRetrieval : callback");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStart : callback");
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStop : callback");

	}
}
