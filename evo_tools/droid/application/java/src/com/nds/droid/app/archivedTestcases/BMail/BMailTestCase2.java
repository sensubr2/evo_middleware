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
 *  File Name           	:  BMailTestCase2.java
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
 * Status of received Normal BMail Should not be Urgent. 
 */
public class BMailTestCase2 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.info("Entering [BMailTestCase2] [init()]");
		return true;
	}

	public void execute() 
	{
		boolean urgent = false;
		
		TestLog.info("Entering [BMailTestCase2] [execute()]");
		try
		{
			TestLog.debug(" [BMailTestCase2][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase2][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the list of BMails received, from which get the BMail with title "Mail0", which
			 * is Normal non-deletable unread BMail.
			 */
			BmailList bmailList = bmailManager.getBMailList(bmailFilter);
			
			while(bmailList.hasNext())
			{
				Bmail bmailElement = (Bmail)bmailList.next();
				if((bmailElement.getTitle().equals(BMailSuite.BMAIL0)))
				{
					urgent = bmailElement.isUrgent();
					break;
				}
			}
			
			TestLog.info("[BMailTestCase2] [execute()] BMail with title "
					+ BMailSuite.BMAIL0 + " is "
					+ (urgent ? "Urgent" : "Regular"));
			if(!urgent)
				setResult(PASS);
			else
			{
				TestLog.info(" [BMailTestCase2][execute] Expected status of BMail with title " + BMailSuite.BMAIL0 + " is Regular but was Urgent.");
				setResult(FAIL);
			}
		}
		catch(BmailException e)
		{
			TestLog.info(" [BMailTestCase2][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.info(" [BMailTestCase2][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.info(" [BMailTestCase2][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.info("Entering [BMailTestCase2] [unInit()]");
	}
}
