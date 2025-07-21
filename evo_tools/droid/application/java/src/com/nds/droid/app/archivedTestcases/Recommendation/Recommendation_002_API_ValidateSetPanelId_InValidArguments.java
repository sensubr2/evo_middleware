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
 * 	 File Name			:	Recommendation_002_API_ValidateSetPanelId_InValidArguments.java              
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
 * <strong>Title: Test case to validate API setPanelId with valid argument </strong>
 *
 * <li>Get an instance of RecommendationFilterParam from RecommendationFilterParam.getRecommendationFilterParam()  </li>
 * <li> read valid  panel id values from XML files </li>
 * <li> set panel id argument to API setPanelId() using API recommendationFilterParam.setPanelId() </li>
 * <li> check for any exception thrown by API setPanelId() </li>
 * <li> if  IllegalArgumentException thrown by API setPanelId() Pass the test case else fail the test case</li>
 * 
 */
public class Recommendation_002_API_ValidateSetPanelId_InValidArguments extends TestCase{

	

	private int panelId;
	private boolean exceptionThrown;
	private RecommendationFilterParam recommendationFilterParam;

	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String, com.nds.droid.framework.testapp.TestCaseParam)
	 */
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: init() : started ");

		 recommendationFilterParam = RecommendationFilterParam
				.getRecommendationFilterParam();

		
		/**
		 * read panelId from XML Recommendation_002_API_ValidateSetPanelId_InValidArguments.xml
		 * */
		panelId = ParameterExtractor.getIntParamValue(param, "panelId");
		
		TestLog
				.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: init() : panelId "
						+ panelId);		

		try {
			
			/**
			 * set panel id to API setPannelId()
			 * */
			recommendationFilterParam.setPanelId(panelId);
			
		} catch (IllegalArgumentException e) {
			TestLog
					.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: IllegalArgumentException In init(): ");
			exceptionThrown=true;
		} catch (Exception e) {
			TestLog
					.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: Exception In init() : ");
			
		}

		TestLog
				.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: init() : end");

		return exceptionThrown;
	}
		
	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 * */
	 public void execute() {

		TestLog
				.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: execute() : start");


		if (exceptionThrown == true) {
			TestLog
					.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: execute() : Tese pass ");
			setResult(PASS);
		} else {

			TestLog
					.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: execute() : Tese Fail ");
			setResult(FAIL);
		}
		 
		
		TestLog
				.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: execute() : end");

	}

	
	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */
	public void unInit() {

		TestLog
				.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: unInit() : start");

		recommendationFilterParam = null;

		TestLog
				.info("Recommendation_002_API_ValidateSetPanelId_InValidArguments: unInit() : end");
		
	}



}
