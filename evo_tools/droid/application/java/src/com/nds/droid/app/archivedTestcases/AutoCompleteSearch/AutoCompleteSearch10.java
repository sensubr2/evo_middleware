/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS  EPG Engine DROID
 *  Task/Module Name   		:  AutoCompleteSearch
 *  File Name               :  AutoCompleteSearch10.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AutoCompleteSearch;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

import com.nds.epg.globalsearch.AutoCompleteSearchResultItem;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;


/*******************************************************************
 * 1) without starting search.                                     *  
 * 2) get a search result with Auto Complete Search Provider .     *
 * 3)  getSearchResultList API should throw GlobalSearchException  *
 *  															   *	
 * *****************************************************************/



public class AutoCompleteSearch10 extends TestCase implements
		AutoCompleteSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	AutoCompleteSearchResultList acsResultList = null;
	AutoCompleteSearchResultItem acsResult = null;
	private boolean status;
	private boolean exceptionRaised;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("[AutoCompleteSearch10] Init Started");
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			gsManager = GlobalSearchManager.getInstance();
			TestLog.debug("[AutoCompleteSearch10] Init Ended");
			status = true;
		} catch (Exception e) {
			TestLog.debug("[AutoCompleteSearch10] Exception in init(): "
					+ e.getMessage());
			status = false;
		}
		return status;
	}

	public void execute() {
		TestLog.debug("[AutoCompleteSearch10] Execute Started");
		acsProvider = gsManager.getAutoCompleteSearchProvider(acsFilter, this);
		try {
			acsResultList = acsProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog
					.debug("GlobalSearchException : while getting search result "
							+ e.getMessageId());
			exceptionRaised = true;
		}

		if (!exceptionRaised) {
			TestLog.debug("TestCase fail");
			setResult(FAIL);
		} else {
			TestLog.debug("TestCase PASS");
			setResult(PASS);
		}
		TestLog.debug("execute ends");
	}

	public void unInit() {
		TestLog.debug("Uninit start");
		acsFilter = null;
		acsProvider = null;
		acsResultList = null;
		gsManager = null;
		TestLog.debug("uninit ends");
	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.debug("onSearchDestroy ");
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.debug("onSearchError ");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.debug("onSearchStart ");
	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.debug("onSearchStop ");
	}
}
