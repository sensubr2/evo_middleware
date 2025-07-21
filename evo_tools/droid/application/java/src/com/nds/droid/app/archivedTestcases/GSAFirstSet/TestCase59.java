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

/* get search results  without starting global search  */
public class TestCase59 extends TestCase implements GlobalSearchListener {

	private GlobalSearchFilter gsFilter = null;
	private SortCriteria sortCriteria = null;
	private GlobalSearchProvider gsProvider = null;
	private GlobalSearchManager gsManager = null;
	private int searchField;
	private int sortType;
	private int order;

	private boolean status;
	private boolean exceptionRaised;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Init started");
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			searchField = ParameterExtractor.getIntParamValue(param,
					"searchField");
			order = ParameterExtractor.getIntParamValue(param, "order");
			sortType = ParameterExtractor.getIntParamValue(param, "sortType");
			gsFilter.setSearchField(searchField);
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

		return status;

	}

	public void execute() {
		TestLog.debug("Execute started");

		try {
			/* Get search result without starting search */
			gsProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			/* exception should raise */
			TestLog
					.debug("GlobalSearchException : while getting search result without starting search "
							+ e.getMessageId());
			exceptionRaised = true;
		}

		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase FAIL : exception not raised ");
			setResult(FAIL);
		}
		TestLog.debug("Execute ended");
	}

	public void unInit() {
		TestLog.debug("uninit started");
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
		TestLog.debug("uninit ended");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchError : callback: status: " + status);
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
		stall(0);

	}
}
