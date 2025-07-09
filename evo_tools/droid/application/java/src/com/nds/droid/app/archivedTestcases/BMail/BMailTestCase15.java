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
 *  File Name           	:  BMailTestCase15.java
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
import com.nds.epg.videoguard.BMailStatusListener;
import com.nds.epg.videoguard.Bmail;
import com.nds.epg.videoguard.BmailException;
import com.nds.epg.videoguard.BmailFilter;
import com.nds.epg.videoguard.BmailList;

/**
 * Delete the BMail, callback should be notified with Status Delete and BMail Count should get decremented.
 */
public class BMailTestCase15 extends TestCase
{
	private static BmailFilter bmailFilter = null;
	
	private static BMailManager bmailManager = null;
	
	private static BmailList bmailList = null;
	
	private static Bmail bmailElement = null;
	
	private BMailStatusListener	listener = null;
	
	private int bmailSize;
	
	private boolean deletable ;
	
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase15] [init()]");
		return true;
	}

	public void execute() 
	{
		TestLog.debug("Entering [BMailTestCase15] [execute()]");
		try
		{
			listener = new BMailListener();
			
			TestLog.debug(" [BMailTestCase15][execute] Creating BMailFilter");
			bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase15][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			bmailManager = BMailManager.getInstance();
			
			TestLog.debug(" [BMailTestCase15][execute] Registering the listener to get the BMail status change");
			bmailManager.addBMailListener(listener);
			
			/* Get the list of BMails received, from which get the BMail with title "Mail7", which
			 * is Normal Deletable unread BMail.
			 */
			bmailList = bmailManager.getBMailList(bmailFilter);
			
			bmailSize = bmailList.size();
			
			while(bmailList.hasNext())
			{
				bmailElement = (Bmail)bmailList.next();
				if((bmailElement.getTitle().equals(BMailSuite.BMAIL7)))
				{
					deletable = bmailElement.isDeleteable();
					break;
				}
			}
			TestLog.info("[BMailTestCase15] [execute()] BMail with title "
					+ BMailSuite.BMAIL7 + " is "
					+ (deletable ? "Deletable" : "UnDeletable"));
			if(deletable)
				bmailElement.delete();
			else
			{
				TestLog.debug(" [BMailTestCase15][execute] Either BMail with title Mail7 is Non-Deletable or it doesn't exists.");
				setResult(FAIL);
			}
			stall(10000); // To wait for the listener to get notified when the status is delete.
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase15][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.debug(" [BMailTestCase15][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase15][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase15] [unInit()]");
		
		TestLog.debug(" [BMailTestCase15][unInit] UnRegistering the listener");
		bmailManager.removeBMailListener(listener);
		
		bmailFilter = null;
		bmailManager = null;
		bmailList = null;
		bmailElement = null;
		listener = null;
	}
	
	/**
	 * Listener to notify the status change when BMail Status has changed to
	 * New, Read or Delete.
	 * 
	 */
	public class BMailListener implements BMailStatusListener
	{
		/**
		 * This method is invoked to notify that the BMail status has changed.
		 * @param status - refers any one of the value as follows :
		 * BMAIL_STATUS_NEW(1)
		 * BMAIL_STATUS_DELETE(2) 
		 * BMAIL_STATUS_READ(3)
		 * BMAIL_STATUS_CHANGED(4)
		 */
		public void bmailStatusChanged(byte status) 
		{
			TestLog.debug("[BMailTestCase15][bmailStatusChanged] BMail status has changed and the status is "
					+ status);
			if (status == BMailStatusListener.BMAIL_STATUS_DELETE)
			{
				TestLog.debug("[BMailTestCase15][bmailStatusChanged] BMail Status is Delete");
				try
				{
					bmailList = bmailManager.getBMailList(bmailFilter);
					int bmailCount = bmailManager.getBmailCount();
					TestLog
							.info("[BMailTestCase15] [bmailStatusChanged] Total Number of BMails after deleting one BMail is "
									+ bmailCount);
					if(bmailCount == (bmailSize-1))
						setResult(PASS);
					else
					{
						TestLog.debug(" [BMailTestCase15][bmailStatusChanged] Expected BMaail Count is" + (bmailSize - 1)+ "but was" + bmailCount);
						setResult(FAIL);
					}
				} 
				catch (BmailException e)
				{
					TestLog.debug(" [BMailTestCase15][bmailStatusChanged] Exception Caught:BmailException ");
					setResult(FAIL);
				}
			}
			else
			{
				setResult(FAIL);
				if (status == BMailStatusListener.BMAIL_STATUS_NEW)
				{
					TestLog.debug("[BMailTestCase15][bmailStatusChanged] BMail Status is New");
				}
				else if (status == BMailStatusListener.BMAIL_STATUS_READ)
				{
					TestLog.debug("[BMailTestCase15][bmailStatusChanged] BMail Status is Read");
				}
				else if (status == BMailStatusListener.BMAIL_STATUS_CHANGED)
				{
					TestLog.debug("[BMailTestCase15][bmailStatusChanged] BMail Status is Changed");
				}
				else
				{
					TestLog.debug("[BMailTestCase15][bmailStatusChanged] No Status");
				}
			}
		}
	}
}
