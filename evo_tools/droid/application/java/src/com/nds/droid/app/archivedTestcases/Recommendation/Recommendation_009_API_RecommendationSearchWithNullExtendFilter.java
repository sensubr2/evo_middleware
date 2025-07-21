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
 * 	 Project Name   	:	NDS EPG Engine DROID          
 * 	 Task/Module Name 	:	RECOMMENDATION
 * 	 File Name			:	Recommendation_009_API_RecommendationSearchWithNullExtendFilter.java              
 * 	 Author				:	SunilH                   
 * 	 Date				:	Aug 6, 2012                   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Recommendation;


import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/**
 * <strong>Start recommendation search with null Extend Filter GlobalSearchFilter.getGlobalSearchFilter()</strong>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get an instance of global search filter using API </li>
 * <li>Get an instance of recommendation RecommendationFilterParam
 * .getRecommendationFilterParam()</li>
 * <li>set source type</li>
 * 
 * 
 * </ol>
 * 
 * */

public class Recommendation_009_API_RecommendationSearchWithNullExtendFilter
		extends TestCase {

	private GlobalSearchFilter gsFilter;
	private boolean exceptionThrown;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String,
	 * com.nds.droid.framework.testapp.TestCaseParam)
	 */

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter :init() started");

		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		;

		try {
			gsFilter.setExtendedFilterParam(null);

			TestLog
					.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter :init(): test case fails");
		} catch (IllegalArgumentException e) {
			TestLog
					.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter :init() IllegalArgumentException ");
			exceptionThrown = true;
		} catch (Exception e) {
			TestLog
					.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter :init() : General Exception ");
		}
		TestLog
				.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter :init() end");
		return false;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */
	public void execute() {

		TestLog
				.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter: execute() : start");

		if (exceptionThrown == true) {
			TestLog
					.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter: execute() : Tese pass ");
			setResult(PASS);
		} else {

			TestLog
					.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter: execute() : Tese Fail ");
			setResult(FAIL);
		}


		TestLog
				.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter: execute() : end");

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */

	public void unInit() {

		TestLog
				.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter: Uninit() : end");

		gsFilter = null;

		TestLog
				.info("Recommendation_009_API_RecommendationSearchWithNullExtendFilter: Uninit() : end");

	}



}
