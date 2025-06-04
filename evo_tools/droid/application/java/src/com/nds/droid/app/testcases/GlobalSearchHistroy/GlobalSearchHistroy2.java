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
 *  Task/Module Name   		:  GlobalSearchHistroy2
 *  File Name               :  GlobalSearchHistroy2.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearchHistroy;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.SearchHistoryItem;
import com.nds.epg.globalsearch.SearchHistoryList;



/************************************************************************
 * 1) clear all histroy.                                                *
 * 2) get search histroy results.                                       *  
 * 3) GlobalSearchException should throw while getting search histroy   *
 *                                                                      *
 *********************************************************************** */
public class GlobalSearchHistroy2 extends TestCase {
	GlobalSearchManager gsManager = null;
	SearchHistoryItem searchHistroy = null;
	SearchHistoryList searchHistoryList = null;
	private boolean exceptionRaised;

	public boolean init(String sequenceId, TestCaseParam param) {

		return true;
	}

	public void execute() {
		gsManager = GlobalSearchManager.getInstance();

		try {

			gsManager.clearHistory();
			/*
			 * Get the history list only if there is no exception raised while
			 * clearing the history.
			 */
			try {
				searchHistoryList = gsManager.getSearchHistory();
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException: while getting histroy "
						+ e.getMessageId());

				exceptionRaised = true;
			}
			if (!exceptionRaised) {
				if (searchHistoryList.size() == 0) {
					setResult(PASS);
					TestLog.info("List Size is 0, hence TestCase PASS");
				} else {
					setResult(FAIL);
					TestLog.info("List size is " + searchHistoryList.size()
							+ ", hence TestCase FAIL");
				}
			} else {
				setResult(FAIL);
				TestLog.info("Exception raised, hence TestCase FAIL");
			}
		} catch (GlobalSearchException e1) {
			TestLog.info("GlobalSearchException: while clearing histroy "
					+ e1.getMessageId());
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsManager = null;
		searchHistroy = null;
	}
}
