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
 *  File Name           	:  BMailTestCase24.java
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
 * The Bmail text update should work.
 */
public class BMailTestCase24 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase24] [init()]");
		return true;
	}

	public void execute() 
	{
		String title = null ;
		
		TestLog.debug("Entering [BMailTestCase24] [execute()]");
		try
		{
			
			TestLog.debug(" [BMailTestCase24][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase24][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the list of BMails received, from which get the BMail with title 'Mail0', which
			 * is Normal non-Deletable BMail.
			 */
			BmailList bmailList = bmailManager.getBMailList(bmailFilter);
			
			while(bmailList.hasNext())
			{
				Bmail bmailElement = (Bmail)bmailList.next();
				if((bmailElement.getTitle().equals(BMailSuite.BMAIL0)))
				{
					title = bmailElement.getTitle();
					break;
				}
			}
			
			if(title.trim().equals(BMailSuite.BMAIL0))
				setResult(PASS);
			else
			{
				TestLog.debug(" [BMailTestCase24][execute] Expected BMail title is " + BMailSuite.BMAIL0 + " but was " + title.trim());
				setResult(FAIL);
			}
				
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase24][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.info(" [BMailTestCase24][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase24][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}

	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase24] [unInit()]");
	}

}
