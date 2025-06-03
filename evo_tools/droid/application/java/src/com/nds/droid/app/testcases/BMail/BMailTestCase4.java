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
 *  File Name           	:  BMailTestCase4.java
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
 * Check whether the BMail is Deletable, when Deletable BMail is sent.
 */
public class BMailTestCase4 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase4] [init()]");
		return true;
	}

	public void execute() 
	{
		boolean deletable = false;
		
		TestLog.debug("Entering [BMailTestCase4] [execute()]");
		try
		{
			TestLog.debug(" [BMailTestCase4][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase4][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the list of BMails received, from which get the BMail with title "Mail1", which
			 * is Normal Deletable BMail.
			 */
			BmailList bmailList = bmailManager.getBMailList(bmailFilter);
			
			while(bmailList.hasNext())
			{
				Bmail bmailElement = (Bmail)bmailList.next();
				if((bmailElement.getTitle().equals(BMailSuite.BMAIL1)))
				{
					deletable = bmailElement.isDeleteable();
					break;
				}
			}
			
			TestLog.info("[BMailTestCase4] [execute()] BMail with title "
					+ BMailSuite.BMAIL1 + " is "
					+ (deletable ? "Deletable" : "UnDeletable"));
			if(deletable)
				setResult(PASS);
			else
			{
				TestLog
						.debug(" [BMailTestCase4][execute] Expected is BMail with title "
								+ BMailSuite.BMAIL1
								+ " is Deletable but was Non-Deletable.");
				setResult(FAIL);
			}
			
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase4][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.debug(" [BMailTestCase4][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase4][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase4] [unInit()]");
	}
	
}
