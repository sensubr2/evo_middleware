/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  BMail
 *  File Name           	:  BMailSuite.java
 *  Author              	:  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.BMail;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*
 * BMail Suite.
 */
public class BMailSuite extends Suite
{
	public TestCaseParam testCaseParam = null;
	
	public static int totalBmails = 0;
	
	public static int totalUrgentBmails = 0;
	
	public static int service1 = 0;
	
	public static int service2 = 0;
	
	public static final int ASCII_VALUE_FOR_A = 65;

	public static final int ASCII_VALUE_FOR_Y = 89;
	
	/*
	 * BMail with title as "Mail0" - Regular, Non-Deletable BMail.
	 */
	public static String BMAIL0 = null;
	
	/*
	 * BMail with title as "Mail1" - Regular, Deletable BMail.
	 */
	public static String BMAIL1 = null;
	
	/*
	 * BMail with title as "" - Regular, Deletable BMail with empty title.
	 */
	public static String BMAIL2 = null;
	
	/*
	 * BMail with title as "Mail3" - Regular, Deletable BMail.
	 */
	public static String BMAIL3 = null;
	
	/*
	 * BMail with title as "Mail4" - Urgent, Deletable BMail.
	 */
	public static String BMAIL4 = null;
	
	/*
	 * BMail with title as "Mail5" - Regular, Deletable BMail with empty BMail body.
	 */
	public static String BMAIL5 = null;
	
	/*
	 * BMail with title as "Mail6" - Urgent, Deletable BMail.
	 */
	public static String BMAIL6 = null;
	
	/*
	 * BMail with title as "Mail7" - Regular, Deletable BMail.
	 */
	public static String BMAIL7 = null;
	
	public void init(TestCaseParam param)
	{
		stall(50000);
		this.testCaseParam = param;
		try
		{
			totalBmails = ParameterExtractor.getIntParamValue(testCaseParam, "Total_BMails");
			totalUrgentBmails = ParameterExtractor.getIntParamValue(testCaseParam, "Total_Urgent_BMails");
			service1 = ParameterExtractor.getIntParamValue(testCaseParam, "Service1");
			service2 = ParameterExtractor.getIntParamValue(testCaseParam, "Service2");
			
			BMAIL0 = ParameterExtractor.getStringParamValue(testCaseParam, "BMail0");
			BMAIL1 = ParameterExtractor.getStringParamValue(testCaseParam, "BMail1");
			BMAIL2 = ParameterExtractor.getStringParamValue(testCaseParam, "BMail2");
			if(BMAIL2.equals("EMPTY"))
				BMAIL2 = "";
			BMAIL3 = ParameterExtractor.getStringParamValue(testCaseParam, "BMail3");
			BMAIL4 = ParameterExtractor.getStringParamValue(testCaseParam, "BMail4");
			BMAIL5 = ParameterExtractor.getStringParamValue(testCaseParam, "BMail5");
			BMAIL6 = ParameterExtractor.getStringParamValue(testCaseParam, "BMail6");
			BMAIL7 = ParameterExtractor.getStringParamValue(testCaseParam, "BMail7");
			
		}
		catch (IllegalArgumentException e) 
		{
		    TestLog.debug(" [BMailSuite][init()] Exception Caught:IllegalArgumentException ");
		}
	}

	public void unInit()
	{
		
	}
}
