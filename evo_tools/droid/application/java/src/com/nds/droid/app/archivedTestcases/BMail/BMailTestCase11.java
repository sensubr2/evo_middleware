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
 *  File Name           	:  BMailTestCase11.java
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
 * Get the first Destination and it should be from 'A' to'X'.
 */
public class BMailTestCase11 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase11] [init()]");
		return true;
	}

	public void execute() 
	{
		char destination1 = '0';
		
		TestLog.debug("Entering [BMailTestCase11] [execute()]");
		try
		{
			TestLog.debug(" [BMailTestCase11][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase11][execute] Setting BMailFilter mask as NO_FILTER_MASK");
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
					destination1 = bmailElement.getDestination1();
					break;
				}
			}
			
			TestLog.info("[BMailTestCase11] [execute()] Destination1 of BMail with title "
					+ BMailSuite.BMAIL0 + " is "
					+ destination1);
			
			if(destination1 >= BMailSuite.ASCII_VALUE_FOR_A || destination1 < BMailSuite.ASCII_VALUE_FOR_Y)
			{
				setResult(PASS);
			}
			else
			{
				TestLog
						.debug(" [BMailTestCase11][execute] Expected dastination1 is 'A' to 'X' but invalid for the BMail with title "
								+ BMailSuite.BMAIL0);
				setResult(FAIL);
			}
			
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase11][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.debug(" [BMailTestCase11][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase11][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase11] [unInit()]");
	}
	
}
