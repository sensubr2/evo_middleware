/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTT_DRM
 *  File Name               :   OTT_DRM_TESTCASE_002_genServiceList.java
 *  Author                  :   Asim Arunava Sahoo
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmServices;

import com.nds.droid.framework.util.TestLog;
import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.playercontext.DisplayMessageEvent;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.playercontext.ViewingStatusEvent;
import com.nds.epg.playercontext.TuneStatusEvent;
import com.nds.epg.playercontext.ComponentStatusEvent;
import com.nds.epg.playercontext.CADRMStatusEvent;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.IPDeliveryDescriptor;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.ContentEncryptionScheme;
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;

/**
 * <Strong><h1>prerequisites :: STB must be boot up with network connectivity</h1>
 * </strong> <Strong><h1>get the service list</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>create serviceFilter instance and set the delivery type value
 * SVC_FILTER_DELIVERY_TYPE_MASK from class <br>
 * </li>
 * 
 * <li>create serviceSelector instance <br>
 * using new operator</li>
 * 
 * <li>create serviceList instance <br>
 * set the service type to DELIVERY_TYPE_IP and create service list using API
 * serviceSelector.createServiceList(Service.DELIVERY_TYPE_IP)</li>
 * 
 * <li>if service list size is not null then testcase passed</li>
 * <br>
 *</ol>
 *</p>
 * 
 */
public class OTTDRM_011_StandByScenario extends TestCase implements StreamStateListener, PlayerContextStatusListener, TimerListener  {

	ServiceSelector serviceSelector = null;
	private ServiceList serviceList = null;
	private DVBServiceFilter serviceFilter;
	private boolean resultStatus;
	private String className = "OTTDRM_011_StandByScenario: ";
	private boolean serviceListStatus;
	private Service service;
	private SIManager SI_MGR;
	IPDeliveryDescriptor IP_DESC = null;
	private PlayerContext playerContext;
	private boolean stnadBysuccess;
	private 	TimerManager 		timerManager;

	public boolean init(String sequenceId, TestCaseParam param) {

		try
		{
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className +"init(): Registered registerTimerListener");
		} 
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "init(): InvalidParameterException:" + e.getMessageId());
		}

		serviceSelector = new ServiceSelector();

		try {
			serviceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);
		} catch (FeatureNotSupportedException e) {
			TestLog.info("In TC 2 FeatureNotSupportedException");
		} catch (InvalidParameterException e) {
			TestLog.info("In TC 2 InvalidParameterException");
		} catch (InvalidServiceFilterException e) {
			TestLog.info("In TC 2 InvalidServiceFilterException");
		}

		TestLog.info("SUITE->serviceList size is : " + serviceList.size());
		if (serviceList.size() > 0) {
			DVBString dVBString = null;
			Service service = null;
			for (int i = 0; i < serviceList.size(); i++) {
				try {
					service = (Service) serviceList.elementAt(i);
					dVBString = service.getName();
					String channelName = dVBString.getString();
					TestLog.info("Channel Name at index " + i + " =========================>" + channelName);

				} catch (InvalidServiceException e) {
					TestLog.info("In TC 2  in PRINT IllegalArgumentException" + e.getMessage());
				}
			}

		}

		try {

			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			try {
				playerContext = PlayerContextManager.getInstance().getContext(0);
			} catch (PlayerContextException e) {
				TestLog.info(className + "PlayerContextException" + e.getMessageId());

			}
			playerContext.addListener(this);

		} catch (InvalidParameterException e) {
			TestLog.info(className + "InvalidParameterException" + e.getMessageId());
		}
		try {
			//serviceSelector.tuneToChannel(OTTDrmServicesSuite.FTA_SERVICE);
			serviceSelector.tuneToChannelByIndex(OTTDrmServicesSuite.FTA_SERVICE);
			TestLog.info("Tuning to FTA services");
		} catch (IllegalArgumentException e) {
			TestLog.info("In TC 2  in TUNE IllegalArgumentException" + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.info("In TC 2  in TUNE ServiceNotFoundException" + e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("In TC 2  in TUNE InvalidLocatorException" + e.getMessage());
		} catch (StreamException e) {
			TestLog.info("In TC 2  in TUNE StreamException" + e.getMessage());
		}
		stall(40 * 1000);
		timerManager.setWaitTime(30*1000);
		return true;
	}

	public void waitTimeComplete(){
		TestLog.info("IN TEST CASE" + className + "Inside execute");
		try {
			if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
				TestLog.info("Making STB normal Mode");
				SystemManager.getInstance().setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
			}

		} catch (InvalidParameterException e) {
			TestLog.info("In TC 16 InvalidParameterException");
		} catch (PersistentStoreException e) {
			TestLog.info("In TC 16  PersistentStoreException");
		}

		stall(30 * 1000);

	}

	public void execute()
	{
		TestLog.info(className + "INSIDE execute()");

		try
        {
            StreamManager.getInstance().getStream().stop();
			TestLog.info(className + "stream stopped");

			timerManager.deRegisterTimerListener(this);

			playerContext.removeListener(this);
        } 
        catch (StreamException e)
        {
            TestLog.info(className + "!!!!! StreamException:" +e.getMessageId());
        }

		stall(10*1000);
	}


	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("streamType->" + streamType + ":::: newState" + newState);

		if (streamType == StreamType.LIVE && newState == StreamStateListener.STREAM_STARTED && !stnadBysuccess) {
			TestLog.info(className + "streamStateChanged() Tuning Successful with no viewing problem");

			try
			{
				SystemManager.getInstance().setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
				TestLog.info(" STB in StandBy mode");
				stnadBysuccess = true;
			}
			catch (InvalidParameterException e)
			{
				TestLog.info("In TC 16 InvalidParameterException");
			}
			catch (PersistentStoreException e)
			{
				TestLog.info("In TC 16  PersistentStoreException");
			}
			//stall(20 * 1000);
		}
	}

	public void unInit() {
		TestLog.info("IN TEST CASE" + className + "Inside unInit");

		try {
			TestLog.info("STB mode -> " + SystemManager.getInstance().getSTBOperatingMode());
			if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL && stnadBysuccess) {
				TestLog.info("STB in Normal Mode");
				resultStatus = true;
			}
		} catch (PersistentStoreException e) {
			TestLog.info("In TC 16  PersistentStoreException");
		}

		

		if (resultStatus) {
			TestLog.info("IN TEST CASE" + className + "PASS");
			setResult(PASS);
		} else {
			TestLog.info("IN TEST CASE" + className + "FAIL");
			setResult(FAIL);
		}
		try {
			TestLog.info("playerContext before" + playerContext.hashCode());
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);

		} catch (InvalidParameterException e) {
			TestLog.info(className + "InvalidParameterException" + e.getMessageId());
		}
		serviceSelector = null;
		serviceList = null;
		serviceFilter = null;
	}

	/* public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {

		TestLog.info(className + " VideoMessage----getNumber---->" + ((ViewingStatusEvent) playerContextEvent).getMessage().getNumber());
		try {
			TestLog.info(className + " VideoMessage----getText--->" + ((ViewingStatusEvent) playerContextEvent).getMessage().getText());
		} catch (VideoGuardException e) {
			TestLog.info(className + " VideoGuardException" + e.getMessage());
		}
		playerContext.removeListener(this);

	} */

	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) 
	{
		TestLog.info("***** INSIDE receivePlayerContextUpdate *****");
		
		int type = playerContextEvent.getType();
		TestLog.info("playerContextEvent type:" +type);

		if(type == PlayerContextEventType.EVENT_TYPE_STREAM_STATE)
		{
			TestLog.info("Recieved EVENT_TYPE_STREAM_STATE");
			validateStreamStateEvent(playerContextEvent);
		}

		if(type == PlayerContextEventType.EVENT_TYPE_VIEWING_STATUS)
		{
			TestLog.info("Recieved EVENT_TYPE_VIEWING_STATUS");
			validateDrmStatusEvent(playerContextEvent);
		}

		if(type == PlayerContextEventType.EVENT_TYPE_TUNE_STATUS)
		{
			TestLog.info("Recieved EVENT_TYPE_TUNE_STATUS");
			validateTuneStatus(playerContextEvent);
		}

		if(type == PlayerContextEventType.EVENT_TYPE_COMPONENT_STATUS)
		{
			TestLog.info("Recieved EVENT_TYPE_COMPONENT_STATUS");
			validateComponentStatus(playerContextEvent);
		}

		if(type == PlayerContextEventType.EVENT_TYPE_BLOCKED_CHANNEL_STATUS)
		{
			TestLog.info("Recieved EVENT_TYPE_BLOCKED_CHANNEL_STATUS");
			validateBlockedStatus(playerContextEvent);
		}
	}

	private void validateStreamStateEvent(PlayerContextEvent playerContextEvent)
	{
		int streamStateVal = ((StreamStateEvent)playerContextEvent).getState();
		TestLog.info(className +"[validateStreamStateEvent] streamStateVal:" + streamStateVal);
	
		int streamTypeVal = ((StreamStateEvent)playerContextEvent).getStreamType();
		TestLog.info(className +"[validateStreamStateEvent] streamTypeVal:" + streamTypeVal);
	}

	private void validateBlockedStatus(PlayerContextEvent playerContextEvent)
	{
		int CAMsg = ((CADRMStatusEvent) playerContextEvent).getMessage().getNumber();
		TestLog.info("[validateBlockedStatus] CAMsg:" + CAMsg);

		int contentProtectionCode = ((CADRMStatusEvent) playerContextEvent).getContentProtectionScheme();
		TestLog.info("[validateBlockedStatus] contentProtectionCode:" + contentProtectionCode);

		try
		{
			TestLog.info("[validateBlockedStatus] CAMsgText:" + ((CADRMStatusEvent) playerContextEvent).getMessage().getText());
		}
		catch(VideoGuardException e)
		{
			TestLog.info("[validateBlockedStatus] !!!!!VideoGuardException:" +e.getExceptionId());
		}
		catch(Exception e)
		{
			TestLog.info("[validateBlockedStatus] !!!!!Exception:");
		}
	}

	private void validateDrmStatusEvent(PlayerContextEvent playerContextEvent)
	{
		int CAMsg = ((CADRMStatusEvent) playerContextEvent).getMessage().getNumber();
		TestLog.info(className + "[validateDrmStatusEvent] CAMsg:" + CAMsg);

		int contentProtectionCode = ((CADRMStatusEvent) playerContextEvent).getContentProtectionScheme();
		TestLog.info(className +"[validateDrmStatusEvent] contentProtectionCode:" + contentProtectionCode);

		try
		{
			TestLog.info(className + "[validateDrmStatusEvent] CAMsgText:" + ((CADRMStatusEvent) playerContextEvent).getMessage().getText());
		}
		catch(VideoGuardException e)
		{
			TestLog.info(className + "[validateDrmStatusEvent] !!!!!VideoGuardException:" +e.getExceptionId());
		}
		catch(Exception e)
		{
			TestLog.info(className + "[validateDrmStatusEvent] !!!!!Exception:");
		}
	}

	private void validateTuneStatus(PlayerContextEvent playerContextEvent)
	{
		TestLog.info(className +"[validateTuneStatus] TuneStatusEvent:" +((TuneStatusEvent) playerContextEvent).getStatus());
	}

	private void validateComponentStatus(PlayerContextEvent playerContextEvent)
	{
		TestLog.info(className +"[validateComponentStatus] getComponentType:"   +((ComponentStatusEvent) playerContextEvent).getComponentType());
		TestLog.info(className +"[validateComponentStatus] getComponentStatus:" +((ComponentStatusEvent) playerContextEvent).getComponentStatus());
	}

}
