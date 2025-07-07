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
 *  File Name           	:  BMailTestCase17.java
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
 * Get the Unread BMail Count after marking the received BMail as read.
 */
public class BMailTestCase17 extends TestCase
{	
	private static BMailManager bmailManager = null;
	
	private static BmailList bmailList = null;
	
	private static Bmail bmailElement = null;
	
	private BMailStatusListener	listener = null;
	
	private boolean read = true;
	
	private int unreadBmailCount_Prev ;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug("Entering [BMailTestCase17] [init()]");
		return true;
	}

	public void execute() 
	{
		TestLog.debug("Entering [BMailTestCase17] [execute()]");
		
		try
		{
			listener = new BMailListener();
			
			TestLog.debug(" [BMailTestCase17][execute] Creating BMailFilter");
			BmailFilter bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase17][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			bmailManager = BMailManager.getInstance();
			
			TestLog.debug(" [BMailTestCase17][execute] Registering the listener to get the BMail status change");
			bmailManager.addBMailListener(listener);
			
			/* Get the list of BMails received, from which get the BMail with title "Mail2", which
			 * is Normal Deletable BMail.
			 */
			bmailList = bmailManager.getBMailList(bmailFilter);
			
			unreadBmailCount_Prev = bmailManager.getUnreadBmailCount();
			
			while(bmailList.hasNext())
			{
				bmailElement = (Bmail)bmailList.next();
				if((bmailElement.getTitle().equals(BMailSuite.BMAIL2)))
				{
					read = bmailElement.isRead();
					break;
				}
			}
			
			if(!(read))
				bmailElement.markAsRead();
			else
			{
				TestLog.debug(" [BMailTestCase17][execute] Either BMail with title " + BMailSuite.BMAIL2 + " is already read or it doesn't exists.");
				setResult(FAIL);
			}
			stall(10000); //To wait for the listener to get notified when the status has changed to read.
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase17][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.debug(" [BMailTestCase17][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase17][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase17] [unInit()]");
		
		bmailManager.removeBMailListener(listener);
		
		bmailManager = null;
		bmailList = null;
		bmailElement = null;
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
			TestLog.debug("[BMailTestCase17][bmailStatusChanged] BMail status has changed and the status is "
					+ status);
			if (status == BMailStatusListener.BMAIL_STATUS_CHANGED || status == BMailStatusListener.BMAIL_STATUS_READ)
			{
				/*
				 * Note : Must have this logic only inside BMAIL_STATUS_READ.
				 * Since EPG Engine is returning the status as
				 * "BMAIL_STATUS_CHANGED" it is handled inside BMAIL_STATUS_READ
				 * and BMAIL_STATUS_CHANGED.And this issue is not fixed in the
				 * code because existing code in EPG is working fine for BMail
				 * Read. Resolving this issue may cause regression in EPG
				 * module. So it is handled in droid accordingly. For further
				 * details refer CQ - ULive00681704
				 */
				
				TestLog.debug("[BMailTestCase17][bmailStatusChanged] BMail Status is either Read or Changed");

				int unreadBmailCount = bmailManager.getUnreadBmailCount();
				TestLog.debug("[BMailTestCase17] [bmailStatusChanged] Total number of Unread BMails are "
						+ unreadBmailCount);
				
				if(unreadBmailCount == (unreadBmailCount_Prev-1))
					setResult(PASS);
				else
				{
					TestLog.debug(" [BMailTestCase17][execute] Expected number of Unread BMails are " + (unreadBmailCount_Prev-1) + " but was " + unreadBmailCount);
					setResult(FAIL);
				}
			}
			else
			{
				setResult(FAIL);
				if (status == BMailStatusListener.BMAIL_STATUS_NEW)
				{
					TestLog.debug("[BMailTestCase17][bmailStatusChanged] BMail Status is New");
				}
				else if (status == BMailStatusListener.BMAIL_STATUS_DELETE)
				{
					TestLog.debug("[BMailTestCase17][bmailStatusChanged] BMail Status is Delete");
				}
				else
				{
					TestLog.debug("[BMailTestCase17][bmailStatusChanged] No Status");
				}
			}
		}
	}
	
}
