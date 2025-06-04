/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name  :  Parental Lock
 *  File Name           	:  TestCase9.java
 *  Author              	:  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ParentalLock;

import java.util.NoSuchElementException;
import java.util.Vector;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;

/**
 * Tune to blocked event from a high parental event with-in parental time-out.
 **/

public class TestCase9 extends TestCase {

	private boolean 		passwordVerify		= false;

	private boolean 		overrideRestriction	= false;

	ServiceSelector 		serviceSelector		= null;

	CAStatusListener 		listener				= null;

	SITableStatListener	siListener			= null;

	SIManager 	    		SI_MGR 				= SIManager.getInstance();
	
	boolean 				isCaStatusCorrect = false;

	private EPGServiceList blockedServiceList;
	
	EventListHelper eventListHelper = null;

	public boolean init(String SequenceId, TestCaseParam param) {

	TestLog.debug("Entering TestCase9: init ");

		eventListHelper = new EventListHelper();
		try {
			if (eventListHelper.generateBlockedEventList()) {
				blockedServiceList = eventListHelper.getBlockedServiceList();
				
				/* Get the block service list before removal */
				TestLog.debug("[init()]: blockedServiceList size before removal:" +blockedServiceList.size());

				/* Remove all block channels */
				boolean removeAll = blockedServiceList.removeAll();
				if (removeAll) {
					TestLog.debug("[init()] Removed all blocked channel");
					PersistentStoreManager persistentStoreManager = PersistentStoreManager.getInstance();
					TestLog.debug("[init()]commit");
					persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
				} else {
					TestLog.debug("[init()] Couldnt remove all blocked channels / list is empty");
					return false;
				}
				
				/* Get the block service list after removal */
				if (eventListHelper.generateBlockedEventList()) {
					EPGServiceList blockedServiceList2 = eventListHelper.getBlockedServiceList();
					TestLog.debug("[init()]: blockedServiceList size after removal:" +blockedServiceList2.size());
				}	
				
				/* block the service */
				ServiceSelector serviceSelector = new ServiceSelector();
				ServiceList serviceList = serviceSelector.getServiceList();
				int channleIndex = serviceList.findService(ParentalLockSuite.blockService);
				DVBService serviceToBeBlocked = (DVBService) serviceList.elementAt(channleIndex);
				
				/* add the service to the block service list and commit */
				blockedServiceList.add(serviceToBeBlocked);
				PersistentStoreManager.getInstance().commit(EPGServiceList.LIST_CATEGORY_BLOCK);
				
				TestLog.debug("[init()] Service added to blocked list");
				stall(EventListHelper.WAIT_FOR_CHANGE);
				
			} else {
				TestLog.debug("[init()] Generation of blocked service list failed");
				return false;
			}
		} catch (IllegalArgumentException e) {
			TestLog.info("[init()]  IllegalArgumentException" + e.getMessage());
			return false;
		} catch (NoSuchElementException e) {
			TestLog.info("[init()]  NoSuchElementException" + e.getMessage());
			return false;
		} catch (InvalidParameterException e) {
			TestLog.info("[init()]  InvalidParameterException" + e.getMessage() + e.getMessageId());
			return false;
		} catch (ObjectNotCreatedException e) {
			TestLog.info("[init()]  ObjectNotCreatedException" + e.getMessage() + e.getExceptionID());
			return false;
		} catch (ServiceNotFoundException e) {
			TestLog.info("[init()]  ServiceNotFoundException" + e.getMessage() + e.getMessageId());
			return false;
		} catch (PersistentStoreException e) {
			TestLog.info("[init()]  PersistentStoreException" + e.getMessage() + e.getExceptionID());
			return false;
		}
		return true;
    }

	public void execute() {

			TestLog.debug("Entering TestCase9: execute ");

			serviceSelector = new ServiceSelector();

			SI_MGR.monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK,
					siListener = new SITableStatListener());

			/* tune to  high parental service */
			try {
				serviceSelector.tuneToChannel(ParentalLockSuite.highParentalService);
			} catch (IllegalArgumentException e) {
				TestLog.debug("[execute()] IllegalArgumentException" + e.getMessage());
			} catch (ServiceNotFoundException e) {
				TestLog.debug("[execute()] ServiceNotFoundException" + e.getMessage() + e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.debug("[execute()] InvalidLocatorException" + e.getMessage() + e.getMessageId());
			} catch (StreamException e) {
				TestLog.debug("[execute()] StreamException" + e.getMessage() + e.getMessageId());
			}

			TestLog.debug("[execute()] Current Channel Number : "
					+ ParentalLockSuite.highParentalService);

			/* get the default password from the ParentalLockSuite */
			TestLog.debug("[execute()] defaultPassword= "+ParentalLockSuite.defaultPassword);
			
			passwordVerify = VideoGuardManager.getInstance()
					.verifyPassword(ParentalLockSuite.defaultPassword);

			TestLog.debug("[execute()] passwordVerify = " + passwordVerify);

				if(passwordVerify)
				{
					overrideRestriction = VideoGuardManager.getInstance().overrideUserRestrictions(UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);
				}
				else
				{
					TestLog.debug("[execute()] passwordVerify FAILED");
				}
				TestLog.debug("[execute()] overrideRestriction = " + overrideRestriction);
				
				stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
	}

       private class SITableStatListener implements MonitorSITableStatusListener {

		boolean GOT_NIT = false, GOT_BAT = false, GOT_SDT = false, GOT_EIT_PF = false, GOT_EIT_SCH = false;

		public void siTableAquired(int tableID, Vector object) {

		    TestLog.logResult("SITableAcquired >>> [Table ID : "+tableID+"]");

		    if(tableID == MonitorSITableStatusListener.NIT_TABLE_ID) {
			GOT_NIT = true; TestLog.debug("GOT NIT");
		    } else if(tableID == MonitorSITableStatusListener.BAT_TABLE_ID) {
			GOT_BAT = true;	TestLog.debug("GOT BAT");
		    } else if(tableID == MonitorSITableStatusListener.SDT_TABLE_ID) {
			GOT_SDT = true;	TestLog.debug("GOT SDT");
		    } else if(tableID == MonitorSITableStatusListener.EIT_SCH_TABLE_ID) {
			GOT_EIT_SCH = true;	TestLog.debug("GOT EIT_SCH");
		    } else if(tableID == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
			GOT_EIT_PF = true;	TestLog.debug("GOT EIT_PF");
		    }

		    if(GOT_EIT_PF) {

					try {
						VideoGuardManager.getInstance().registerCAStatusListener(listener = new CAStatusParentalListener());
						
						serviceSelector.tuneToChannel(ParentalLockSuite.blockService);

						TestLog.debug("Current Channel Number : " + ParentalLockSuite.blockService);
						
					} catch (InvalidParameterException e) {
						TestLog.debug("[siTableAquired()] InvalidParameterException" + e.getMessage() + e.getMessageId());
					} catch (IllegalArgumentException e) {
						TestLog.debug("[siTableAquired()] IllegalArgumentException" + e.getMessage());
					} catch (ServiceNotFoundException e) {
						TestLog.debug("[siTableAquired()] ServiceNotFoundException" + e.getMessage() + e.getMessageId());
					} catch (InvalidLocatorException e) {
						TestLog.debug("[siTableAquired()] InvalidLocatorException" + e.getMessage() + e.getMessageId());
					} catch (StreamException e) {
						TestLog.debug("[siTableAquired()] StreamException" + e.getMessage() + e.getMessageId());
					}
					stall(EventListHelper.WAIT_FOR_CA_NOTIFICATION);

			SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, siListener);
			siListener = null;
		    }
		}
    	}

	public class CAStatusParentalListener implements CAStatusListener {

		public void caStatusChange(CAStatus caStatus, int purchaseStatus,
			Locator eventLocator, int notificationType){

			TestLog.debug("[caStatusChange()] Got caStatusChange Callback" + notificationType);

			if (notificationType == CANotificationType.CURRENT_EVENT)
			{
				TestLog.debug("[caStatusChange()] Got CA Status Change Notification For Current Event");

				TestLog.debug("[caStatusChange()] Current Channel Number : " + serviceSelector.getCurrentChannelNumber());

				CAMessage caMsg = caStatus.getCAMessage();

				TestLog.debug("[caStatusChange()] caMsg.getNumber()" + caMsg.getNumber());

				if(caMsg.getNumber() == caMsg.CHANNEL_BLOCKED)
				{
					TestLog.debug("[caStatusChange()] Got CA Status as CHANNEL_BLOCKED as expected.");
					isCaStatusCorrect = true;
				}
				else
				{
					TestLog.debug("[caStatusChange()] No CA Status as CHANNEL_BLOCKED");
				}
			}
			else if (notificationType == CANotificationType.FUTURE_EVENT)
			{
				TestLog.debug("[caStatusChange()] Got CA Status Change Notification For Future Event");
			}
			else
			{
				TestLog.debug("[caStatusChange()] No CA Status Change Notification!");
			}
		}
	}

	public void unInit() {

		TestLog.debug("Entering TestCase9: unInit");
		try {
			/* deregister the CA status listener */
			if(listener != null)
			{
				TestLog.debug("[unInit()] deregister CA status listener");
				VideoGuardManager.getInstance().deRegisterCAStatusListener(listener);
				listener = null;
			}
			/* deregister the SI status listener */
			if(siListener != null)
			{
				TestLog.debug("[unInit()] deregister SI status listener");
				SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, siListener);
				siListener = null;
			}
			
			/* remove all block services */
			
			/* Get the block service list before removal */
			TestLog.debug("[uninit()]: blockedServiceList size before removal:" +blockedServiceList.size());
			
			if (blockedServiceList != null) {
				boolean removeStatus = blockedServiceList.removeAll();
				if (removeStatus) {
					TestLog.debug("[unInit()] Removed all blocked channel");
						PersistentStoreManager.getInstance().commit(
								EPGServiceList.LIST_CATEGORY_BLOCK);
					} else {
					TestLog.debug("[unInit()] Couldnt remove all blocked channels");
				}
			}
			
			/* Get the block service list after removal */
			if (eventListHelper.generateBlockedEventList()) {
				EPGServiceList blockedServiceList2 = eventListHelper.getBlockedServiceList();
				TestLog.debug("[uninit()]: blockedServiceList size after removal:" +blockedServiceList2.size());
			}	
			
			if(isCaStatusCorrect){
				TestLog.debug("[unInit()] CHANNEL_BLOCKED ca status recieved. Testcase PASS");
				setResult(PASS);
			}
			else{
				TestLog.debug("[unInit()] CHANNEL_BLOCKED ca status not recieved. Testcase FAIL");
				setResult(FAIL);
			}
			
		}	catch (InvalidParameterException e) {
			TestLog.debug("[unInit()] InvalidParameterException"
					+e.getMessage());
			setResult(FAIL);
		}catch (PersistentStoreException e) {
			TestLog.debug("[unInit()] PersistentStoreException"
					+e.getMessage());
			setResult(FAIL);
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("[unInit()] PersistentStoreException"
					+e.getMessage());
			setResult(FAIL);
		} 

		if(serviceSelector != null)
		{
			serviceSelector = null;
		}
	}
}

