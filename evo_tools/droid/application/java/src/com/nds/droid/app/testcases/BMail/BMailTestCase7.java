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
 *  File Name           	:  BMailTestCase7.java
 *  Author              	:  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.BMail;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.videoguard.BMailManager;
import com.nds.epg.videoguard.BmailException;
import com.nds.epg.videoguard.BmailFilter;
import com.nds.epg.videoguard.BmailList;

/**
 * All Slots have BMails and send a new BMail, the size of the BMailList should not change.
 */
public class BMailTestCase7 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.info("Entering [BMailTestCase7] [init()]");
		return true;
	}

	public void execute() 
	{
		TestLog.debug("Entering [BMailTestCase7] [execute()]");
		try
		{
			
			TestLog.debug(" [BMailTestCase7][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase7][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the list of BMails received. */
			BmailList bmailList = bmailManager.getBMailList(bmailFilter);
			
			int bmaillistSize = bmailList.size();
			if(bmaillistSize == BMailSuite.totalBmails)
				setResult(PASS);
			else
			{
				TestLog.debug(" [BMailTestCase7][execute] Expected number of BMails are "
								+ BMailSuite.totalBmails + " but was " + bmaillistSize);
				setResult(FAIL);
			}
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase7][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase7][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase7] [unInit()]");
	}
}
