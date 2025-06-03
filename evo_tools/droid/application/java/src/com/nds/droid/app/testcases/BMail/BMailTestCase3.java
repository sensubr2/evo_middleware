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
 *  File Name           	:  BMailTestCase3.java
 *  Author              	:  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.BMail;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.videoguard.BMailManager;
import com.nds.epg.videoguard.BmailFilter;

/**
 * Get the UnRead Bmail count.
 */
public class BMailTestCase3 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase3] [init()]");
		return true;
	}

	public void execute() 
	{
		TestLog.debug("Entering [BMailTestCase3] [execute()]");
		try
		{
			
			TestLog.debug(" [BMailTestCase3][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase3][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the number of UnRead BMails */
			int unreadBmailCount = bmailManager.getUnreadBmailCount();
					
			TestLog
					.info("[BMailTestCase3] [execute()] Total Number of Unread BMail Count is "
							+ unreadBmailCount);
			if(unreadBmailCount == BMailSuite.totalBmails)
				setResult(PASS);
			else
			{
				TestLog.debug(" [BMailTestCase3][execute] Expected number of Unread BMails are " + BMailSuite.totalBmails + " but was " + unreadBmailCount);
				setResult(FAIL);
			}
			
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase3][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase3] [unInit()]");
	}
	
}
