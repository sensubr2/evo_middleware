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
 *  File Name           	:  BMailTestCase19.java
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
 * When Expiry date less than the current date, the BMail should get removed from the list.
 */
public class BMailTestCase19 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase19] [init()]");
		return true;
	}

	public void execute() 
	{
		int flag = 0;
		TestLog.debug("Entering [BMailTestCase19] [execute()]");
		try
		{
			
			TestLog.debug(" [BMailTestCase1][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase1][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the list of BMails received, from which get the BMail with title 'Mail5', which
			 * is Normal BMail with expiry date less than the current date.
			 */
			BmailList bmailList = bmailManager.getBMailList(bmailFilter);
			
			while(bmailList.hasNext())
			{
				Bmail bmailElement = (Bmail)bmailList.next();
				if((bmailElement.getTitle().equals(BMailSuite.BMAIL5)))
				{
					flag= 1;
					TestLog.debug(" [BMailTestCase19][execute] BMail with title " + BMailSuite.BMAIL5 + " is not expired.");
					setResult(FAIL);
					break;
				}
			}
			
			if(flag == 0)
				setResult(PASS);
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase19][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.debug(" [BMailTestCase19][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase19][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase19] [unInit()]");
	}
	
}
