package com.nds.droid.app.testcases.OTTDrmServices;

import java.util.Random;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.ContentEncryptionScheme;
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
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;

public class OTTDRM_021_HybridContinousChannelZap extends TestCase implements StreamStateListener, TimerListener,PlayerContextStatusListener  {

	ServiceSelector serviceSelector = null;
	private ServiceList serviceList = null;
	Service service;
	private EnhancedServiceFilter serviceFilter;
	ServiceLocator serviceLocator = null;
	private boolean resultStatus;
	private String className = "OTTDRM_021_HybridContinousChannelZap: ";
	private TimerManager timerManager;
	private PlayerContext playerContext;
	public static int count =-1;
	public static int serviceListSize;
	public static int runTimeCount = 40;
	public static int streamstateCallbackCount;
	private int[] myIntArray;

	public boolean init(String sequenceId, TestCaseParam param) {

		
		timerManager = new TimerManager();
		serviceSelector = new ServiceSelector();
		myIntArray = new int[]{0,11,13,14,17,18,13,14,17,18,0,1,2,17,0,3,18,17,19,11,14,15,20,2,0,5,1,3,15,0,5,1,3,12,0,5,1,13,2,0,5,14,3,18,0,17,
							20,2,0,5,1,3,15,0,5,1,3,12,0,5,1,13,2,0,5,14,3,18,0,17, 0,11,13,14,11,18,0,1,2,17,0,3,18,17,19,11,14,15,20,2};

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

		try {
			serviceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);
		} catch (FeatureNotSupportedException e) {
			TestLog.info(className + "In TC  FeatureNotSupportedException");
		} catch (InvalidParameterException e) {
			TestLog.info(className + "In TC  InvalidParameterException");
		} catch (InvalidServiceFilterException e) {
			TestLog.info(className + "In TC  InvalidServiceFilterException");
		}
		try {

			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

		} catch (InvalidParameterException e) {
			TestLog.info(className + "InvalidParameterException" + e.getMessageId());
		}
		
		serviceListSize = serviceList.size();
		TestLog.info("Size of service List::"+serviceListSize);
		try {
			timerManager.registerTimerListener(this);
			TestLog.info("Inside registerTimerListener");

		} catch (InvalidParameterException e) {
			TestLog.info(" init(): InvalidParameterException: " + e.getMessageId());
		}
		try {
			playerContext = PlayerContextManager.getInstance().getContext(0);
		} catch (PlayerContextException e) {
			TestLog.info(className + "PlayerContextException" + e.getMessageId());
			
		}
		playerContext.addListener(this);
		timerManager.setWaitTime(10 * 1000);
		stall(3 *60 * 1000);
		return true;
	}
	
	
	
	public void waitTimeComplete() {
		TestLog.info("Inside waitCallback");
		
		TestLog.info("count --> " + count);
		TestLog.info("runTimeCount --> " + runTimeCount);
		count++;

		if (count < runTimeCount) {

			DVBString dVBString = null;
			Service service = null;

			TestLog.info("Tuning to Index --> " + myIntArray[count]);
			try {
				service = (Service) serviceList.elementAt(myIntArray[count]);
				dVBString = service.getName();
				String channelName = dVBString.getString();
				TestLog.info("Channel Name at index " + count + " =========================>" + channelName);
				serviceSelector.tuneToChannelByIndex(myIntArray[count]);
				TestLog.info("Tuning to index -->" + count + "<-- services");
			} catch (IllegalArgumentException e) {
				TestLog.info("In TC 2  in TUNE IllegalArgumentException" + e.getMessage());
			} catch (ServiceNotFoundException e) {
				TestLog.info("In TC 2  in TUNE ServiceNotFoundException" + e.getMessage());
			} catch (InvalidLocatorException e) {
				TestLog.info("In TC 2  in TUNE InvalidLocatorException" + e.getMessage());
			} catch (StreamException e) {
				TestLog.info("In TC 2  in TUNE StreamException" + e.getMessage());
			} catch (InvalidServiceException e) {
				TestLog.info("In TC 2  in TUNE InvalidServiceException" + e.getMessage());
			}
			
			stall(30 * 1000);
		} else {
			TestLog.info("Unregistering timer manager");
			timerManager.deRegisterTimerListener(this);
			stall(0);
		}
		
	}

	public void execute() {
		TestLog.info("Channel zap Inside Execute");
		TestLog.info("streamstateCallbackCount---> Final "+streamstateCallbackCount);
		TestLog.info("count---> Final "+count);
		if(streamstateCallbackCount > count)
		{
			resultStatus = true;
		}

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

		stall(20*1000);
	}
	
	public void unInit() {

		TestLog.info(className + "unInit() start");
		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
		serviceSelector = null;
		serviceList = null;
		serviceFilter = null;
		serviceLocator = null;
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Inside StreamState Call back");
		streamstateCallbackCount++;
		TestLog.info("streamstateCallbackCount--->"+streamstateCallbackCount);
		timerManager.setWaitTime(10 * 1000);

	}

	/* public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {

		TestLog.info("VideoMessage---->" +count+"---> OSD no"+ ((ViewingStatusEvent) playerContextEvent).getMessage().getNumber());
		try {
			TestLog.info("VideoMessage---->" +count+"---> OSD Msg"+ ((ViewingStatusEvent) playerContextEvent).getMessage().getText());
		} catch (VideoGuardException e) {
			TestLog.info(className + "VideoGuardException" + e.getMessage());
		}

	}*/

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
