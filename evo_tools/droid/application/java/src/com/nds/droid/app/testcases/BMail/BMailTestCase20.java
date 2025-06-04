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
 *  File Name           	:  BMailTestCase20.java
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
 * Read the received BMail and delete it, the size of BMailList should decrement by 1.
 */
public class BMailTestCase20 extends TestCase
{
	private static BmailFilter bmailFilter = null;
	
	private static BMailManager bmailManager = null;
	
	private static BmailList bmailList = null;
	
	private static Bmail bmailElement = null;
	
	BMailStatusListener	listener = null;
	
	int bmailSize_initial = 0 ;

	private boolean read = true;
	
	private static int deleteFlag = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.info("Entering [BMailTestCase20] [init()]");
		return true;
	}

	public void execute() 
	{
		TestLog.debug("Entering [BMailTestCase20] [execute()]");
		try
		{
			listener = new BMailListener();
			
			TestLog.debug(" [BMailTestCase20][execute] Creating BMailFilter");
			bmailFilter = BmailFilter.getBmailFilter();
			
			TestLog.debug(" [BMailTestCase20][execute] Setting BMailFilter mask as NO_FILTER_MASK");
			bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);
			
			bmailManager = BMailManager.getInstance();
			
			TestLog.debug(" [BMailTestCase20][execute] Registering the listener to get the BMail status change");
			bmailManager.addBMailListener(listener);
			
			/* Get the list of BMails received, from which get the BMail with title "Mail3", which
			 * is Regular Deletable BMail.
			 */
			bmailList = bmailManager.getBMailList(bmailFilter);
			
			bmailSize_initial = bmailList.size();
			
			while(bmailList.hasNext())
			{
				bmailElement = (Bmail)bmailList.next();
				if((bmailElement.getTitle().equals(BMailSuite.BMAIL3)))
				{
					read = bmailElement.isRead();
					break;
				}
			}
			
			if(!(read))
				bmailElement.markAsRead();
			else
			{
				TestLog.debug(" [BMailTestCase20][execute] Either BMail with title " + BMailSuite.BMAIL3 + " is already read or BMail6 doesn't exists.");
				setResult(FAIL);
			}
			
			stall(10000); // To wait for the listener to get notified when the status has
						  // changed to read and delete.
		}
		catch(BmailException e)
		{
			TestLog.debug(" [BMailTestCase20][execute] Exception Caught:BmailException ");
			setResult(FAIL);
		}
		catch(NoSuchElementException e)
		{
			TestLog.debug(" [BMailTestCase20][execute] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch(Exception e)
		{
			TestLog.debug(" [BMailTestCase20][execute] Exception Caught:Exception ");
			setResult(FAIL);
		}
	}
	
	public void unInit() 
	{
		TestLog.debug("Entering [BMailTestCase20] [unInit()]");
		
		TestLog.debug(" [BMailTestCase20][unInit] UnRegistering the listener");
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
			TestLog.debug("[BMailTestCase20][bmailStatusChanged] BMail status has changed and the status is "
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
				
				TestLog.debug("[BMailTestCase20][bmailStatusChanged] BMail Status is either Read or Changed");
				try 
				{
					deleteFlag = 1;
					bmailElement.delete();
				} 
				catch (BmailException e) 
				{
					TestLog.debug("[BMailTestCase20][bmailStatusChanged] Exception Caught:BmailException");
					setResult(FAIL);
				}
			}
			else if (status == BMailStatusListener.BMAIL_STATUS_DELETE)
			{
				TestLog.debug("[BMailTestCase20][bmailStatusChanged] BMail Status is Delete");
				if(deleteFlag == 1)
				{
					try
					{
						bmailList = bmailManager.getBMailList(bmailFilter);
						int bmailSize = bmailList.size();
					
						if (bmailSize == (bmailSize_initial - 1))
							setResult(PASS);
						else
						{
							TestLog.debug(" [BMailTestCase20][bmailStatusChanged] Expected total number of Bmails are " + (bmailSize_initial - 1) + " but was "+ bmailSize);
							setResult(FAIL);
						}
					} 
					catch (BmailException e)
					{
						TestLog.debug(" [BMailTestCase20][bmailStatusChanged] Exception Caught:BmailException ");
						setResult(FAIL);
					}
				}
				else
				{
					TestLog.debug(" [BMailTestCase20][bmailStatusChanged] Expected is BMail to be read before deleting but it is not read.");
					setResult(FAIL);
				}
			}
			else
			{
				setResult(FAIL);
				if (status == BMailStatusListener.BMAIL_STATUS_NEW)
					TestLog.debug("[BMailTestCase20][bmailStatusChanged] BMail Status is New");
				else
					TestLog.debug("[BMailTestCase20][bmailStatusChanged] No Status");
			}
		}
	}
}
