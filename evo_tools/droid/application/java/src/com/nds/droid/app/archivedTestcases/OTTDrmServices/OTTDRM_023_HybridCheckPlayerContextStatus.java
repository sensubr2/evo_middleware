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
 *  File Name               :   OTTDRM_003_HybridCheckPlayerContextStatus.java
 *  Author                  :   Asim Arunava Sahoo
 *
 *****************************************************************************
 */


package com.nds.droid.app.testcases.OTTDrmServices;

import com.nds.droid.framework.util.TestLog;
import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.ContentEncryptionScheme;
import com.nds.epg.playercontext.DisplayMessageEvent;

import com.nds.droid.app.helper.ServiceSelector;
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

/**
 * <Strong><h1>prerequisites :: STB must be boot up with network connectivity</h1>
 * </strong> <Strong><h1>get consolidated service list both (CA and DRM related
 * service)</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>
 * Register the ServiceListUpdateListener listener for service list status.</li>
 * <li>
 * Set the STB mode to hybrid mode and calling API manual tune for both CA and
 * DRM using API
 * TP_SRM_MGR.selectTransportStream(TransportStreamManager.TUNER_1,
 * TP_SRM_MGR.getDefaultTransportStream(frontEndType[0]));
 * TP_SRM_MGR.selectTransportStream(TransportStreamManager.TUNER_1,
 * TP_SRM_MGR.getDefaultTransportStream(frontEndType[1]));</li>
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


public class OTTDRM_023_HybridCheckPlayerContextStatus extends TestCase implements PlayerContextStatusListener, TimerListener
{
	private ServiceList 		serviceList = null;
	private DVBServiceFilter 	serviceFilter;
	private boolean 			resultStatus;
	private String 				className = "OTTDRM_023_HybridCheckPlayerContextStatus: ";
	private boolean 			drmStatus;
	private boolean 			caStatus;
	private TimerManager  	timerManager;
	private Service 			service;
	private TransportStreamManager TP_SRM_MGR;
	private SIManager 			SI_MGR = SIManager.getInstance();
	private boolean 			servicelistvalidation = true;
	private PlayerContext 		playerContext;
	private ServiceSelector 	serviceSelector = new ServiceSelector();

	private int chNum = OTTDrmServicesSuite.SRVC_INDX_CA_SCRAMBLED;
	private boolean isLast;
	
	public boolean init(String sequenceId, TestCaseParam param)
	{
		boolean status = true;
		
		TestLog.info(className + "INSIDE init()");
		
		try
		{
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			
			playerContext = PlayerContextManager.getInstance().getContext(0);
			playerContext.addListener(this);

			stall(15 * 1000);
			timerManager.setWaitTime(10 * 1000);
		} 
		catch (PlayerContextException e)
		{
			TestLog.info(className + "init() !!!!!PlayerContextException:" + e.getMessageId());
		}
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "init() !!!!!InvalidParameterException:" + e.getMessageId());
		}
		
		return true;
	}

	public void waitTimeComplete()
	{
		try
		{
			serviceSelector.tuneToChannelByIndex(chNum);
			TestLog.info("init() Tuning to service");
			stall(40*1000);
		} 
		catch (IllegalArgumentException e) 
		{
			TestLog.info("init() !!!!!IllegalArgumentException:" + e.getMessage());
		} 
		catch (ServiceNotFoundException e) 
		{
			TestLog.info("init() !!!!!ServiceNotFoundException:" + e.getMessage());
		} 
		catch (InvalidLocatorException e)
		{
			TestLog.info("init() !!!!!InvalidLocatorException:" + e.getMessage());
		} 
		catch (StreamException e)
		{
			TestLog.info("init() !!!!!StreamException:" + e.getMessage());
		}

		if(!isLast)
		{
			isLast = true;
			chNum = OTTDrmServicesSuite.SRVC_INDX_OTT_DRM;
			timerManager.setWaitTime(30 * 1000);
		}
	}
	
	public void execute()
	{
		TestLog.info(className + "INSIDE execute()");

		try
        {
            StreamManager.getInstance().getStream().stop();
			TestLog.info(className + "stream stopped");

			playerContext.removeListener(this);
        } 
        catch (StreamException e)
        {
            TestLog.info(className + "!!!!! StreamException:" +e.getMessageId());
        }

		stall(10*1000);
	}

	public void unInit() 
	{
		TestLog.info(className + "INSIDE unInit()");

		if (resultStatus && drmStatus && caStatus) 
		{
			TestLog.info(className + "<<<< TESTCASE PASSED >>>>");
			setResult(PASS);
		} 
		else 
		{
			TestLog.info( className + "<<<< TESTCASE FAILED >>>> drmStatus:" +drmStatus+ " resultStatus:" +resultStatus+ " caStatus:" +caStatus);
			setResult(FAIL);
		}
		
		serviceSelector = null;
		serviceList = null;
		serviceFilter = null;
		playerContext = null;
	}
	
	
	/**
     * Notification when there is a change in the player context status. The
     * player context event contains the information on the type of notification
     * and the event for which the notification is sent. Application needs to
     * interpret the notification based on the type that is mentioned in the
     * PlayerContextEvent and determine if the notification was sent for service
     * status, tuning status, CA status, component running status, stream state
     * or review buffer state.
     * 
     * @param playerContextEvent
     *            Type of the player context event.
     * @see com.nds.epg.playercontext.PlayerContextEvent PlayerContextEvent
     * @see com.nds.epg.playercontext.BlockedChannelStatusEvent
     * @see com.nds.epg.playercontext.CAStatusEvent
     * @see com.nds.epg.playercontext.DisplayMessageEvent
     * @see com.nds.epg.playercontext.StreamStateEvent
     * @see com.nds.epg.playercontext.TuneStateEvent
     * @see com.nds.epg.playercontext.UnknownCASEvent
     * @see com.nds.epg.playercontext.ViewingStatusEvent
     * 
     */
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) 
	{
		TestLog.info("***** INSIDE receivePlayerContextUpdate *****");
		
		int type = playerContextEvent.getType();
		TestLog.info("playerContextEvent type:" +type);

		if(type == PlayerContextEventType.EVENT_TYPE_STREAM_STATE)
		{
			validateStreamStateEvent(playerContextEvent);
		}

		if(type == PlayerContextEventType.EVENT_TYPE_VIEWING_STATUS)
		{
			validateDrmStatusEvent(playerContextEvent);
		}

		if(type == PlayerContextEventType.EVENT_TYPE_TUNE_STATUS)
		{
			validateTuneStatus(playerContextEvent);
		}

		if(type == PlayerContextEventType.EVENT_TYPE_COMPONENT_STATUS)
		{
			validateComponentStatus(playerContextEvent);
		}
	}

	public void validateStreamStateEvent(PlayerContextEvent playerContextEvent)
	{
		int streamStateVal = ((StreamStateEvent)playerContextEvent).getState();
		TestLog.info(className +"[validateStreamStateEvent] streamStateVal:" + streamStateVal);
	
		int streamTypeVal = ((StreamStateEvent)playerContextEvent).getStreamType();
		TestLog.info(className +"[validateStreamStateEvent] streamTypeVal:" + streamTypeVal);

		if( (streamStateVal == StreamStateEvent.STREAM_STATE_STARTED) &&
			(streamTypeVal  == StreamStateEvent.STREAM_TYPE_LIVE))
		{
			TestLog.info(className + "[validateStreamStateEvent] STREAM STARTED");
			resultStatus = true;
		}
	}

	public void validateDrmStatusEvent(PlayerContextEvent playerContextEvent)
	{
		int CAMsg = ((CADRMStatusEvent) playerContextEvent).getMessage().getNumber();
		TestLog.info(className + "[validateDrmStatusEvent] CAMsg:" + CAMsg);

		int contentProtectionCode = ((CADRMStatusEvent) playerContextEvent).getContentProtectionScheme();
		TestLog.info(className +"[validateDrmStatusEvent] contentProtectionCode:" + contentProtectionCode);

		if( (CAMsg == VideoGuardMessage.CLEAR) && 
			(contentProtectionCode == ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_DRM) )
		{
			TestLog.info(className + "[validateDrmStatusEvent] Recieved CONTENT_ENCRYPTION_SCHEME_VG_DRM");
			drmStatus = true;
		}

		if( (CAMsg == VideoGuardMessage.CLEAR) && 
			(contentProtectionCode == ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE) )
		{
			TestLog.info(className + "[validateDrmStatusEvent] Recieved CONTENT_ENCRYPTION_SCHEME_NONE");
			caStatus = true;
		}
	}

	public void validateTuneStatus(PlayerContextEvent playerContextEvent)
	{
		TestLog.info(className +"[validateTuneStatus] TuneStatusEvent:" +((TuneStatusEvent) playerContextEvent).getStatus());
	}

	public void validateComponentStatus(PlayerContextEvent playerContextEvent)
	{
		TestLog.info(className +"[validateComponentStatus] getComponentType:"   +((ComponentStatusEvent) playerContextEvent).getComponentType());
		TestLog.info(className +"[validateComponentStatus] getComponentStatus:" +((ComponentStatusEvent) playerContextEvent).getComponentStatus());
	}
}
