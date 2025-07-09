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
 *  File Name           	:  BMailTestCase12.java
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
 * Get the second Destination and it should be from 'A' to'X'.
 */
public class BMailTestCase12 extends TestCase
{
	
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase12] [init()]");
		return true;
	}
	
	public void execute() 
	{
		char destination2 ='0';
		
		TestLog.debug("Entering [BMailTestCase12] [execute()]");
		try
		{
			TestLog.debug(" [BMailTestCase1][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase1][execute] Setting BMailFilter mask as NO_FILTER_MASK");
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
					destination2 = bmailElement.getDestination2();
					break;
				}
			}
			
			TestLog.info("[BMailTestCase12] [execute()] Destination2 of BMail with title "
					+ BMailSuite.BMAIL0 + " is "
					+ destination2);
			
			if(destination2 >= BMailSuite.ASCII_VALUE_FOR_A || destination2 < BMailSuite.ASCII_VALUE_FOR_Y)
			{
				setResult(PASS);
			}
			else
			{
				TestLog
						.debug(" [BMailTestCase12][execute] Expected destination2 is 'A' to 'X' but invalid for the BMail with title "
								+ BMailSuite.BMAIL0);
				setResult(FAIL);
			}
			
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase12][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.debug(" [BMailTestCase12][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase12][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase12] [unInit()]");
	}
}
