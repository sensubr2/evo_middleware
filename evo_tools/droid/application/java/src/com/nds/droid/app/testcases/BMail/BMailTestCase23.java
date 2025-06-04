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
 *  File Name           	:  BMailTestCase23.java
 *  Author              	:  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.BMail;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.videoguard.BMailManager;
import com.nds.epg.videoguard.BmailException;
import com.nds.epg.videoguard.BmailFilter;
import com.nds.epg.videoguard.BmailList;

/**
 * Try to get the next BMail in the list, after the last BMail, exception should be thrown.
 */
public class BMailTestCase23 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase23] [init()]");
		return true;
	}

	public void execute() 
	{
		TestLog.debug("Entering [BMailTestCase23] [execute()]");
		try
		{
			
			TestLog.debug(" [BMailTestCase23][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase23][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the list of BMails received.
			 */
			BmailList bmailList = bmailManager.getBMailList(bmailFilter);
			
			while(bmailList.hasNext())
			{
				bmailList.next();
			}
			
			bmailList.next();
			
			TestLog.debug(" [BMailTestCase23][execute] Expected NoSuchElementException to be thrown but it is not thrown.");
			setResult(FAIL);
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase23][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.info(" [BMailTestCase23][execute] Exception Caught:NoSuchElementException ");
			setResult(PASS);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase23][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}

	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase23] [unInit()]");
	}

}
