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
 *  File Name           	:  BMailTestCase21.java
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
 * Bmail sent to the particular channel should be shown on that channel.
 */
public class BMailTestCase21 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase21] [init()]");
		return true;
	}

	public void execute() 
	{
		boolean canBeShown = false;
		
		TestLog.debug("Entering [BMailTestCase21] [execute()]");
		
		try
		{
			TestLog.debug(" [BMailTestCase21][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase21][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the list of BMails received, from which get the BMail with title 'Mail5', which
			 * is Normal BMail.
			 */
			BmailList bmailList = bmailManager.getBMailList(bmailFilter);
			
			while(bmailList.hasNext())
			{
				Bmail bmailElement = (Bmail)bmailList.next();
				if((bmailElement.getTitle().equals(BMailSuite.BMAIL5)))
				{
					canBeShown = bmailElement.canBeShown(BMailSuite.service1);
					break;
				}
			}
			
			if(canBeShown)
				setResult(PASS);
			else
			{
				TestLog.debug(" [BMailTestCase21][execute] BMail with title Mail5 cann't be shown on the particular channel.");
				setResult(FAIL);
			}
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase21][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.info(" [BMailTestCase21][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase21][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}

	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase21] [unInit()]");
	}
}
