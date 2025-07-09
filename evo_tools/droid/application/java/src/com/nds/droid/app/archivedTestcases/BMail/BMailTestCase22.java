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
 *  File Name           	:  BMailTestCase22.java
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
 * Bmail sent to the particular channel sholud not be shown on other channels.
 */
public class BMailTestCase22 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase22] [init()]");
		return true;
	}

	public void execute() 
	{
		boolean canBeShown = false;
		
		TestLog.debug("Entering [BMailTestCase22] [execute()]");
		try
		{
			
			TestLog.debug(" [BMailTestCase22][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase22][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the list of BMails received, from which get the BMail with title 'Mail3', which
			 * is Normal BMail channel specific to '101'.
			 */
			BmailList bmailList = bmailManager.getBMailList(bmailFilter);
			
			while(bmailList.hasNext())
			{
				Bmail bmailElement = (Bmail)bmailList.next();
				if((bmailElement.getTitle().equals(BMailSuite.BMAIL3)))
				{
					/*
					 * This is always true if a Non-Promo Bmail is sent.
					 */
					canBeShown = bmailElement.canBeShown(BMailSuite.service2);
					break;
				}
			}
			
			if(canBeShown)
			{
				TestLog
						.debug(" [BMailTestCase22][execute] Expected is BMail with title "
								+ BMailSuite.BMAIL3
								+ " can't be shown on service2 but canBeShown is true.");
				setResult(FAIL);
			}
			else
				setResult(PASS);
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase22][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.info(" [BMailTestCase22][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase22][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}

	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase22] [unInit()]");
	}
}
