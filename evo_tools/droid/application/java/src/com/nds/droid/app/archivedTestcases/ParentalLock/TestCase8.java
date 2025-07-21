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
 *  File Name           	:  TestCase8.java
 *  Author              	:  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ParentalLock;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;
/**
 * Tune to low parental event from a high parental event after parental
 * time-out.
 **/

public class TestCase8 extends TestCase {

	private boolean passwordVerify = false;

	private boolean overrideRestriction = false;

	ServiceSelector serviceSelector = null;

	CAStatusListener listener = null;

	boolean multipleCallback = false;
	
	VideoGuardControl videoGuardControl = null;
	
	boolean isCaStatusCorrect = false;

	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.debug("Entering TestCase8: init ");
		
		try{	
			passwordVerify = VideoGuardManager.getInstance()
					.verifyPassword(ParentalLockSuite.defaultPassword);
			
			if (passwordVerify) {
					
				videoGuardControl = SystemManager.getInstance().getVideoGuardControl();
				
				TestLog.debug("videoGuardControl.getParentalRating =" + videoGuardControl.getParentalRating());

				if(videoGuardControl.getParentalRating() != 0)
				{
					/* set the min parental rating. This is just to ensure low parental service is tuned with low parental level */
					videoGuardControl.setParentalRating(0);

					SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
				}	
			}
		
		} catch (InvalidParameterException e) {
						TestLog.debug("[init()] InvalidParameterException : " + e.getMessage() + e.getMessageId());
		} catch (PersistentStoreException e) {
						TestLog.debug("[init()] PersistentStoreException " + e.getMessage() + e.getExceptionID());
		}
			
		videoGuardControl = null;
		


			serviceSelector = new ServiceSelector();

			try {
				/* tune to a high parental service and wait for parental timeout */
				serviceSelector.tuneToChannel(ParentalLockSuite.highParentalService);
				
				TestLog.debug("[init()] Current Channel Number : "
						+ ParentalLockSuite.highParentalService);

				/* get the default password from the ParentalLockSuite */
				TestLog.debug("[init()] defaultPassword= "+ParentalLockSuite.defaultPassword);
				
				passwordVerify = VideoGuardManager.getInstance()
						.verifyPassword(ParentalLockSuite.defaultPassword);

				TestLog.debug("[init()] passwordVerify = " + passwordVerify);

				if (passwordVerify) {
					overrideRestriction = VideoGuardManager.getInstance()
							.overrideUserRestrictions(
									UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);
				} else {
					TestLog.debug("[init()] Wrong password");
					return false;
				}
				TestLog.debug("overrideRestriction = " + overrideRestriction);
								
			} catch (IllegalArgumentException e) {
				TestLog.debug("[init()]  IllegalArgumentException" + e.getMessage());
				return false;
			} catch (NoSuchElementException e) {
				TestLog.debug("[init()]  NoSuchElementException" + e.getMessage());
				return false;
			} catch (ServiceNotFoundException e) {
				TestLog.debug("[init()]  ServiceNotFoundException" + e.getMessage() + e.getMessageId());
				return false;
			} catch (InvalidLocatorException e) {
				TestLog.debug("[init()]  ServiceNotFoundException" + e.getMessage() + e.getMessageId());
				return false;
			} catch (StreamException e) {
				TestLog.debug("[init()]  ServiceNotFoundException" + e.getMessage() + e.getMessageId());
				return false;
			}
			
			/* Wait for more than 2 minutes for parental lock  time out */
			stall(EventListHelper.WAIT_FOR_PARENTAL_LOCK_TIMEOUT_LIMIT);
			
			return true;
	}

	public void execute() {

		TestLog.debug("Entering TestCase8: execute ");

		TestLog.debug("Current Channe Number : "
				+ serviceSelector.getCurrentChannelNumber());

			try {
				VideoGuardManager.getInstance().registerCAStatusListener(
						listener = new CAStatusParentalListener());
				
				serviceSelector.tuneToChannel(ParentalLockSuite.lowParentalService);
				
				TestLog.debug("Current Channel Index : "
						+ ParentalLockSuite.lowParentalService);
				
			} catch (InvalidParameterException e) {
				TestLog.debug("[execute()] InvalidParameterException" + e.getMessage() + e.getMessageId());
			} catch (IllegalArgumentException e) {
				TestLog.debug("[execute()] IllegalArgumentException" + e.getMessage());
			} catch (ServiceNotFoundException e) {
				TestLog.debug("[execute()] ServiceNotFoundException" + e.getMessage() + e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.debug("[execute()] InvalidLocatorException" + e.getMessage() + e.getMessageId());
			} catch (StreamException e) {
				TestLog.debug("[execute()] StreamException" + e.getMessage() + e.getMessageId());
			}

			stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
	}

	public class CAStatusParentalListener implements CAStatusListener {

		public void caStatusChange(CAStatus caStatus, int purchaseStatus,
				Locator eventLocator, int notificationType) {

			if (multipleCallback != true) {
				TestLog.debug("[caStatusChange()] Got caStatusChange Callback" + notificationType);

				if (notificationType == CANotificationType.CURRENT_EVENT) {
					TestLog
							.debug("[caStatusChange()] Got CA Status Change Notification For Current Event");

					TestLog.debug("[caStatusChange()] Current Channel Number : "
							+ serviceSelector.getCurrentChannelNumber());

					CAMessage caMsg = caStatus.getCAMessage();

					TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

					if (caMsg.getNumber() == caMsg.PARENTAL_RATING_EXCEEDED) {
						TestLog.debug("[caStatusChange()] Got CA Status as PARENTAL_RATING_EXCEEDED");
					} else {
						TestLog.debug("[caStatusChange()] No CA Status as PARENTAL_RATING_EXCEEDED. This is expected");
						/* set the result as true */
						isCaStatusCorrect = true;
						multipleCallback = true;
						stall(0);
					}

				} else if (notificationType == CANotificationType.FUTURE_EVENT) {
					TestLog
							.debug("[caStatusChange()] No CA Status Change Notification For Future Event");
				} else {
					TestLog.debug("[caStatusChange()] No CA Status Change Notification!");
				}
			} else {
				TestLog.debug("[caStatusChange()] ignoring unexpected callback");
			}
		}
	}

	public void unInit() {

		TestLog.debug("Entering TestCase8: unInit");

		try {

			/* deregister the CA status listener */
			if(listener != null)
			{
				TestLog.debug("[unInit()] deregister CA status listener");
				VideoGuardManager.getInstance().deRegisterCAStatusListener(listener);
				listener = null;
			}
			
			if(isCaStatusCorrect){
				TestLog.debug("[unInit()] PARENTAL_RATING_EXCEEDED ca status not recieved. Testcase PASS");
				setResult(PASS);
			}
			else{
				TestLog.debug("[unInit()] PARENTAL_RATING_EXCEEDED ca status recieved. Testcase FAIL");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog.debug("[unInit()] InvalidParameterException : " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		}

		serviceSelector = null;

	}

}
