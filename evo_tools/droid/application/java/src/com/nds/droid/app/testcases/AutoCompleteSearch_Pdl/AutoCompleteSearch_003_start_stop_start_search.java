package com.nds.droid.app.testcases.AutoCompleteSearch_PDL;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.xtvsi.DiskEvent;

/***********************************************************************************************
 * 1) Set following filters: * SourceType ,SearchField , SearchLanguage , SearchString , TimeLimt , MaxResults
 * 2) Start Auto Complete Search with valid search string and stop immediately
 * 3)Start search again with new String. 
 * 4) wait for search completed notification . 
 * 5) Once search completed notification got pass test case. * *
 *********************************************************************************************** 
 **/
public class AutoCompleteSearch_003_start_stop_start_search extends TestCase implements AutoCompleteSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	private String searchLanguage;
	private int searchField;
	private int source;
	private TestCaseParam tcp;
	private String searchString;
	private boolean status;

	private boolean searchCompleted;
	private DiskEvent firstEvent;
	private int catalogueId;
	private int classificationId;
	private String regionId;
	String tc = "AutoCompleteSearch_start_stop_search";
	boolean first_stop;
	private String secondSearchStr;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info(tc + " Init Started");
			tcp = param;
			DroidConfig droidCfg = new DroidConfig();
			droidCfg.openDroidCfgFile();

			searchLanguage = droidCfg.getString("AUTOCOMPLETE", "LANGUAGE");
			regionId = droidCfg.getString("AUTOCOMPLETE", "REGION_ID");
			catalogueId = droidCfg.getInteger("AUTOCOMPLETE", "CATALOG_ID");
			classificationId = droidCfg.getInteger("AUTOCOMPLETE", "CLASSIFICATION_ID");
			searchString = droidCfg.getString("AUTOCOMPLETE", "SEARCH_STR");
			searchField = droidCfg.getInteger("AUTOCOMPLETE","SEARCH_FIELD");
			source = droidCfg.getInteger("AUTOCOMPLETE","SOURCE_TYPE");
			secondSearchStr = droidCfg.getString("AUTOCOMPLETE","SEARCH_STR_2");
			droidCfg.closeFile();

			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			acsFilter.setTimeLimit(6000);
			acsFilter.setMaxResults(10);

			acsFilter.setSearchField(searchField);
			acsFilter.setSearchLanguage(searchLanguage);
			acsFilter.setSource(source);
			acsFilter.setCatalogueId(catalogueId);
			acsFilter.setRegionId(regionId);
			System.out.println(" [AutoCompleteSearch1] Init :: CatalogueID " + catalogueId);

			gsManager = GlobalSearchManager.getInstance();
			TestLog.info(tc + " Init Ended: timeLimit: " + 50000 + " maxResults: " + 1000 + " searchField: " + searchField + " searchLanguage: " + searchLanguage + " source: " + source
					+ " searchString: " + searchString);

			status = true;
		} catch (Exception e) {
			TestLog.info(tc + " Exception in init(): " + e.getMessage());
			System.out.println(tc + " Exception in init(): " + e.getMessage());
			status = false;
		}

		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			try {

				System.out.println(" Search Started with string 1 " + searchString);
				acsProvider = gsManager.getAutoCompleteSearchProvider(acsFilter, this);

				acsProvider.startSearch(searchString);
				acsProvider.stopSearch();

			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException raised");
				System.out.println("IllegalArgumentException raised");
				status = false;

			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException: startSearch(): " + e.getMessageId());

				status = false;
			}
		}

		System.out.println(tc + " init : Calling stall ");
		/* Start the timer only if the status == true. */
		if (status) {
			stall(20000);
		}

		System.out.println(tc + " Status " + status);
		return status;
	}

	public void execute() {

		if (searchCompleted) {
			TestLog.info(tc + " PASS");
			System.out.println(" Search Complete pass");
			setResult(PASS);
		} else {
			TestLog.info(tc + " FAIL. Search not Completed.");
			System.out.println(tc + " FAIL. Search not Completed.");
			setResult(FAIL);
		}

		/* Dispose the session as its no more in use. */
		try {
			acsProvider.dispose();
			stall(10000);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException: dispose(): " + e.getMessageId());
		}

		TestLog.info(tc + " Execute Ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("SEARCH COMPLETED");
		// System.out.println("ONSearchStart search Completed ");
		try {
			AutoCompleteSearchResultList list = autoCompleteProvider.getSearchResultList();
			TestLog.info(tc + " Search Result List Size " + list.size());
			/* To make sure test case passes for second search only */
			if ((list.size() > 0) && first_stop) {
				searchCompleted = true;
			}
		} catch (GlobalSearchException e) {

			TestLog.info(tc + " onSearchStart Exception:: " + e);
		}

	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("onSearchError: Search Error");

	}

	public void onSearchDestroy(AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("onSearchDestroy: Search Session Destroyed ");
		System.out.println("onSearchDestroy: Search Session Destroyed ");

	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("TestCase :Search  Stop ");

		first_stop = true;
		stall(50000);
		TestLog.info(tc + "onSearchStop Search Started");
		System.out.println(tc + "onSearchStop Search Started");
		try {
			if (first_stop) {
				acsProvider.startSearch(secondSearchStr);
			}
		} catch (GlobalSearchException e) {
			TestLog.info(" onSearchStop :: Global Search Exception");
		}
	}

	public void unInit() {
		TestLog.info(tc + "Uninit  start");
		System.out.println("Uninit  start");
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
