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
 * 2) Start Auto Complete Search with invalid search string 
 * 3) wait for search completed notification . 
 * 4) Once search completed notification got pass test case. * *
 *********************************************************************************************** 
 **/
public class AutoCompleteSearch_002_junk extends TestCase implements AutoCompleteSearchListener {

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
	String tc = "AutoCompleteSearch_junk";

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info(tc+" Init Started");
			tcp = param;

			searchField = SearchFields.TITLE;

			source = SourceType.VOD;
			DroidConfig droidCfg = new DroidConfig();
			droidCfg.openDroidCfgFile();

			searchLanguage = droidCfg.getString("AUTOCOMPLETE", "LANGUAGE");
			regionId = droidCfg.getString("AUTOCOMPLETE", "REGION_ID");
			catalogueId = droidCfg.getInteger("AUTOCOMPLETE", "CATALOG_ID");
			classificationId = droidCfg.getInteger("AUTOCOMPLETE", "CLASSIFICATION_ID");
			searchField = droidCfg.getInteger("AUTOCOMPLETE","SEARCH_FIELD");
			source = droidCfg.getInteger("AUTOCOMPLETE","SOURCE_TYPE");
			searchString = droidCfg.getString("AUTOCOMPLETE","SEARCH_JUNK_STR");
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
			TestLog.info(tc+" Init Ended: timeLimit: " + 50000 + " maxResults: " + 1000 + " searchField: " + searchField + " searchLanguage: " + searchLanguage + " source: "
					+ source + " searchString: " + searchString);

			status = true;
		} catch (Exception e) {
			TestLog.info(tc+" Exception in init(): " + e.getMessage());
			System.out.println(tc+" Exception in init(): " + e.getMessage());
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

			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException raised");
				System.out.println("IllegalArgumentException raised");
				status = false;

			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException: startSearch(): " + e.getMessageId());
				// System.out.println("GlobalSearchException: startSearch(): " +
				// e.getMessageId());
				status = false;
			}
		}

		System.out.println(tc + " init : Calling stall ");
		/* Start the timer only if the status == true. */
		if (status) {
			stall(10000);
		}

		System.out.println(tc + " Status " + status);
		return status;
	}

	public void execute() {
		TestLog.info(tc+" Execute Started");
		System.out.println(tc+" Execute Started");
		if (searchCompleted) {
			TestLog.info(tc+" PASS");
			System.out.println(" Search Complete pass");
			setResult(PASS);
		} else {
			TestLog.info(tc+" FAIL. Search not Completed.");
			System.out.println(tc+" FAIL. Search not Completed.");
			setResult(FAIL);
		}

		/* Dispose the session as its no more in use. */
		try {
			acsProvider.dispose();
			stall(10000);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException: dispose(): " + e.getMessageId());
		}

		TestLog.info(tc+" Execute Ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("SEARCH COMPLETED");
		// System.out.println("ONSearchStart search Completed ");
		try {
			AutoCompleteSearchResultList list = autoCompleteProvider.getSearchResultList();
			TestLog.info(" Search Result List Size " + list.size());
			if (list.size() == 0)
				searchCompleted = true;
		} catch (GlobalSearchException e) {

			TestLog.info(tc + " onSearchStart Exception:: " + e);
		}
		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("onSearchError: Search Error");
		// System.out.println("onSearchError: Search Error " + status);

		stall(0);
	}

	public void onSearchDestroy(AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("onSearchDestroy: Search Session Destroyed ");
		System.out.println("onSearchDestroy: Search Session Destroyed ");

		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("TestCase :Search  Stop ");
		System.out.println("TestCase :Search  Stop ");

		/* Stop the wait timer. */
		stall(0);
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
