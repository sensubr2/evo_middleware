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
 *  File Name           	:  BMailTestCase13.java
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
 * Send a Normal BMail and an Urgent BMail and get the corresponding Count.
 */
public class BMailTestCase13 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase13] [init()]");
		return true;
	}

	public void execute() 
	{
		TestLog.debug("Entering [BMailTestCase13] [execute()]");
		try
		{
			
			TestLog.debug(" [BMailTestCase13][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase13][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the number of total,unread and unreadUrgent Bmail Count.*/
			
			int currentBmailCount = bmailManager.getBmailCount();
			TestLog.info("[BMailTestCase13] [execute()] Total Number of BMails are "
					+ currentBmailCount);
			
			int unreadBmailCount = bmailManager.getUnreadBmailCount();
			TestLog.info("[BMailTestCase13] [execute()] Total Number of Unread BMails are "
					+ unreadBmailCount);
			
			int unreadUrgentBmailCount = bmailManager.getUnreadUrgentBmailCount();
			TestLog.info("[BMailTestCase13] [execute()] Total Number of Unread Urgent BMails are "
					+ unreadUrgentBmailCount);
			
			if(currentBmailCount == BMailSuite.totalBmails && unreadBmailCount == BMailSuite.totalBmails && unreadUrgentBmailCount == BMailSuite.totalUrgentBmails)
			{
				setResult(PASS);
			}
			else
			{
				TestLog.debug(" [BMailTestCase13][execute]  Expected number of BMails are " + BMailSuite.totalBmails + " but was " + currentBmailCount);
				TestLog.debug(" [BMailTestCase13][execute]  Expected number of Unread BMails are " + BMailSuite.totalBmails + " but was " + unreadBmailCount);
				TestLog.debug(" [BMailTestCase13][execute]  Expected number of Unread Urgent BMails are " + BMailSuite.totalUrgentBmails + " but was " + unreadUrgentBmailCount);
				setResult(FAIL);
			}
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase13][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase13] [unInit()]");
	}
}
