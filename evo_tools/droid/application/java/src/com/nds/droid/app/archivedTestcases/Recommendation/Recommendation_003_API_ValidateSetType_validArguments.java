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
 * 	 File Name			:	Recommendation_003_API_ValidateSetType_validArguments.java              
 * 	 Author				:	SunilH                   
 * 	 Date				:	Aug 6, 2012                   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Recommendation;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.RecommendationFilterParam;

/**
 * <strong>Title: Test case to validate API setType with valid argument </strong>
 *
 * <li>Get an instance of RecommendationFilterParam from RecommendationFilterParam.getRecommendationFilterParam()  </li>
 * <li> read valid recommendation type  from XML files </li>
 * <li> set panel id argument to API setType() using API recommendationFilterParam.setType() </li>
 * <li> check for any exception thrown by API setType() </li>
 * <li> if  no Exception thrown by API setType() Pass the test case else fail the test case</li>
 * 
 */
public class Recommendation_003_API_ValidateSetType_validArguments extends TestCase{

	

	private int recommendationType;
	private boolean exceptionNotThrown;
	private RecommendationFilterParam recommendationFilterParam;

	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String, com.nds.droid.framework.testapp.TestCaseParam)
	 */
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("Recommendation_003_API_ValidateSetType_validArguments: init() : started ");

		 recommendationFilterParam = RecommendationFilterParam
				.getRecommendationFilterParam();

		
		/**
		 * read panelId from XML Recommendation_003_API_ValidateSetType_validArguments.xml
		 * */
		recommendationType = ParameterExtractor.getIntParamValue(param, "recommendationType");
		
		TestLog
				.info("Recommendation_003_API_ValidateSetType_validArguments: init() : panelId "
						+ recommendationType);		

		try {
			/**
			 * set panel id to API setType()
			 * */
			recommendationFilterParam.setType(recommendationType);
			exceptionNotThrown=true;
		} catch (IllegalArgumentException e) {
			TestLog
					.info("Recommendation_003_API_ValidateSetType_validArguments: IllegalArgumentException In init(): ");
		} catch (Exception e) {
			TestLog
					.info("Recommendation_003_API_ValidateSetType_validArguments: Exception In init() : ");
			
		}

		TestLog
				.info("Recommendation_003_API_ValidateSetType_validArguments: init() : end");

		return exceptionNotThrown;
	}
		
	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 * */
	 public void execute() {

		TestLog
				.info("Recommendation_003_API_ValidateSetType_validArguments: execute() : start");


		if (exceptionNotThrown == true) {
			TestLog
					.info("Recommendation_003_API_ValidateSetType_validArguments: execute() : Tese pass ");
			setResult(PASS);
		} else {

			TestLog
					.info("Recommendation_003_API_ValidateSetType_validArguments: execute() : Tese Fail ");
			setResult(FAIL);
		}
		 
		
		TestLog
				.info("Recommendation_003_API_ValidateSetType_validArguments: execute() : end");

	}

	
	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */
	public void unInit() {

		TestLog
				.info("Recommendation_003_API_ValidateSetType_validArguments: unInit() : start");

		recommendationFilterParam = null;

		TestLog
				.info("Recommendation_003_API_ValidateSetType_validArguments: unInit() : end");
		
	}



}
