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
 * 	 File Name			:	Recommendation_006_API_ValidateSetSearchType_inValidArguments.java              
 * 	 Author				:	SunilH                   
 * 	 Date				:	Aug 6, 2012                   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Recommendation;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;


/**
 * <strong>Title: Test case to validate API setType with valid argument </strong>
 * 
 * <li>Get an instance of GlobalSearchFilter from
 * GlobalSearchFilter.getGlobalSearchFilter() API</li>
 * <li>read valid search
 * type from XML files</li> 
 * <li>set search type to API setSearchType() using API
 * GlobalSearchFilter.setSearchType()</li>
 * <li>check for any exception thrown by
 * API setSearchType()</li> 
 * <li>if there is an IllegalArgumentException thrown by API
 * setSearchType() Pass the test case else fail the test case</li>
 * 
 */
public class Recommendation_006_API_ValidateSetSearchType_inValidArguments extends
		TestCase {

	private GlobalSearchFilter globalSearchFilter;
	private int searchType;
	private boolean exceptionThrown;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String,
	 * com.nds.droid.framework.testapp.TestCaseParam)
	 */

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: init() : started ");

		globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();

		searchType = ParameterExtractor.getIntParamValue(param, "searchType");
		TestLog
				.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: init() : searchType "
						+ searchType);

		try {
			globalSearchFilter.setSearchType(searchType);

		} catch (IllegalArgumentException e) {
			TestLog
					.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: init() : IllegalArgumentException Thrown");
			exceptionThrown = true;
		} catch (Exception e) {
			TestLog
					.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: init() : General Exception Thrown ");

		}

		TestLog
				.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: init() : end ");
		return exceptionThrown;

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */

	public void execute() {
		TestLog
				.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: execute() : started ");

		if (exceptionThrown == true) {
			TestLog
					.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: execute() : Tese pass ");
			setResult(PASS);
		} else {

			TestLog
					.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: execute() : Tese Fail ");
			setResult(FAIL);
		}

		TestLog
				.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: execute() : end ");

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */

	public void unInit() {

		TestLog
				.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: unInit() : started ");

		globalSearchFilter = null;

		TestLog
				.info("Recommendation_006_API_ValidateSetSearchType_inValidArguments: unInit() : end ");

	}

}
