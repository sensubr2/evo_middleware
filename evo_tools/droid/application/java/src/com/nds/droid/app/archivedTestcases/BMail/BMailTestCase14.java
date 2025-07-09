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
 *  File Name           	:  BMailTestCase14.java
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
import com.nds.epg.videoguard.Bmail;
import com.nds.epg.videoguard.BmailException;
import com.nds.epg.videoguard.BmailFilter;
import com.nds.epg.videoguard.BmailList;

/**
 * Exception should be thrown when delete the BMail which is set as UnDeletable by the BroadCaster.
 */
public class BMailTestCase14 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase14] [init()]");
		return true;
	}

	public void execute() 
	{
		int flag = 0;
		TestLog.debug("Entering [BMailTestCase14] [execute()]");
		try
		{
			
			TestLog.debug(" [BMailTestCase1][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase1][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			BmailList bmailList = bmailManager.getBMailList(bmailFilter);
			
			/* 
			 * Get the Non-Deletable BMail from the BMailList.
			 */
			while(bmailList.hasNext())
			{
				Bmail bmailElement = (Bmail)bmailList.next();
				if(!(bmailElement.isDeleteable()))
				{
					flag = 1;
					TestLog.info("[BMailTestCase14] [execute()] BMail with title "
							+ bmailElement.getTitle() + " is Non-Deletable");
					bmailElement.delete();
					TestLog.debug("[BMailTestCase14] [execute()] Expecting the exception to be thrown but not thrown.");
					setResult(FAIL);
					break;
				}
			}
			if(flag == 0)
			{
				TestLog.debug("[BMailTestCase14] [execute()] No Non-Deletable BMail in the BMail List.");
				setResult(FAIL);
			}
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase14][execute] Exception Caught:BmailException ");
			setResult(PASS);
		}
		catch(NoSuchElementException e)
		{
			TestLog.debug(" [BMailTestCase14][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase14][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase14] [unInit()]");
	}
	
}
