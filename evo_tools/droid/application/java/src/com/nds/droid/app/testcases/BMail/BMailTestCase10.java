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
 *  File Name           	:  BMailTestCase10.java
 *  Author              	:  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.BMail;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.videoguard.BMailManager;
import com.nds.epg.videoguard.Bmail;
import com.nds.epg.videoguard.BmailException;
import com.nds.epg.videoguard.BmailFilter;
import com.nds.epg.videoguard.BmailList;

/**
 * Send a BMail message with the specified language.
 */
public class BMailTestCase10 extends TestCase
{
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase10] [init()]");
		return true;
	}

	public void execute() 
	{
		int titleLangType = -1;
		
		TestLog.debug("Entering [BMailTestCase10] [execute()]");
		try
		{
			TestLog.debug(" [BMailTestCase10][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase10][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			BMailManager bmailManager = BMailManager.getInstance();
			
			/* Get the list of BMails received, from which get the BMail with title 'Mail0', which
			 * is a Normal non-Deletable BMail.
			 */
			BmailList bmailList = bmailManager.getBMailList(bmailFilter);
			
			while(bmailList.hasNext())
			{
				Bmail bmailElement = (Bmail)bmailList.next();
				if((bmailElement.getTitle().equals(BMailSuite.BMAIL0)))
				{
					titleLangType = bmailElement.getTitleLangType();
					break;
				}
			}
			
			TestLog.info("[BMailTestCase10] [execute()] BMail Title Language Type with title "
					+ BMailSuite.BMAIL0 + " is "
					+ titleLangType );
			if(titleLangType == DVBString.DVB_CHARSET_8859 || 
					titleLangType == DVBString.DVB_CHARSET_ANSI || 
					titleLangType == DVBString.DVB_CHARSET_ARABIC || 
					titleLangType == DVBString.DVB_CHARSET_CYRILLIC || 
					titleLangType == DVBString.DVB_CHARSET_GB2312 || 
					titleLangType == DVBString.DVB_CHARSET_GREEK || 
					titleLangType == DVBString.DVB_CHARSET_HEBREW || 
					titleLangType == DVBString.DVB_CHARSET_LATIN5 || 
					titleLangType == DVBString.DVB_CHARSET_UNICODE)
			{
				setResult(PASS);
			}
			else
			{
				TestLog.debug(" [BMailTestCase10][execute] Invalid BMail Title Language Type for the BMail with title " + BMailSuite.BMAIL0);
				setResult(FAIL);
			}
			
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase10][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.debug(" [BMailTestCase10][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase10][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase10] [unInit()]");
	}
}
