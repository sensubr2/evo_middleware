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
 *  File Name               :   OTTDRM_004_HybridCheckContentProtectionScheme
 *  Author                  :   Asim Arunava Sahoo
 *
 *****************************************************************************
 */


package com.nds.droid.app.testcases.OTTDrmServices;

import java.util.Vector;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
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
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;
import com.nds.epg.system.ClientProfile;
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

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.ServiceListUpdateEvent;
import com.nds.epg.si.ServiceListUpdateListener;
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
import com.nds.epg.videoguard.ContentEncryptionScheme;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardStatusEvent;
import com.nds.epg.videoguard.VideoGuardStatusListener;
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;

/**
 * <Strong><h1>prerequisites :: STB must be boot up with network connectivity</h1>
 * </strong> <Strong><h1>Check content protection scheme for (CA and DRM related
 * service)</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * 
 * <li>Create serviceFilter instance and set the delivery type value
 * SVC_FILTER_DELIVERY_TYPE_MASK from class <br>
 * </li>
 * <li>create serviceList instance <br>
 * set the service type to DELIVERY_TYPE_IP and create service list using API
 * serviceSelector.createServiceList(Service.DELIVERY_TYPE_IP)</li>
 * 
 * <li>
 * Register the PlayerContextStatusListener listener for protection scheme
 * status.</li>
 * <li>
 * Tune to both CA and DRM service and check the content protection scheme</li>
 * <li></li>
 * 
 * 
 * <br>
 *</ol>
 *</p>
 * 
 */

public class OTTDRM_024_HybridCheckContentProtectionScheme extends TestCase implements PlayerContextStatusListener,VideoGuardStatusListener, StreamStateListener, TimerListener 
{
	private 	ServiceSelector 	serviceSelector = null;
	private 	ServiceList 		serviceList = null;
	private 	DVBServiceFilter 	serviceFilter;
	private 	boolean				resultStatus;
	private 	boolean				streamStarted;
	private 	boolean				streamStopped;
	private     boolean 			isSecondTune = false;
	private     boolean 			caStatus;
	private     boolean 			drmStatus;
	private     boolean 			clearStatus;
	private 	String 				className = "OTTDRM_024_HybridCheckContentProtectionScheme: ";
	private 	Service 			service;
	private 	PlayerContext 		playerContext;
	private 	TimerManager 		timerManager;
	//private     int					chNum = OTTDrmServicesSuite.DRM_SERVICE1;
				CAStatusListener 	listener = null;

	private static final int TUNE_CA_CLEAR  	= 1;
	private static final int TUNE_OTT_CLEAR 	= 2;
	private static final int TUNE_CA_SCRAMBLED  = 3;
	private static final int TUNE_OTT_DRM  		= 4;
	private static final int TUNE_STOP  		= 5;
	private int nextStatus = TUNE_CA_CLEAR;
	
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.info(className + "INSIDE init()");
		serviceSelector = new ServiceSelector();
		
		try
		{
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER,this);
			TestLog.info(className +"init(): Registered STREAM_STATE_LISTENER");

			playerContext = PlayerContextManager.getInstance().getContext(0);
			playerContext.addListener(this);
			TestLog.info(className +"init(): Registered PlayerContextManager");

			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className +"init(): Registered registerTimerListener");

			stall(40*1000);
			timerManager.setWaitTime(10*1000);
		} 
		catch (PlayerContextException e)
		{
			TestLog.info(className + "init(): PlayerContextException:" + e.getMessageId());
		}
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "init(): InvalidParameterException:" + e.getMessageId());
		}

		return true;
	}

	public void waitTimeComplete()
	{
		switch(nextStatus)
		{
			case TUNE_CA_CLEAR:
				tuneToService(OTTDrmServicesSuite.SRVC_INDX_CA_CLEAR);
				nextStatus = TUNE_OTT_CLEAR;
				
				stall(40*1000);
				timerManager.setWaitTime(30*1000);
			break;

			case TUNE_OTT_CLEAR:
				if(streamStarted && clearStatus)
				{
					streamStarted = false;
					clearStatus   = false;

					tuneToService(OTTDrmServicesSuite.SRVC_INDX_OTT_CLEAR);
					nextStatus = TUNE_CA_SCRAMBLED;

					stall(40*1000);
					timerManager.setWaitTime(30*1000);
				}
			break;

			case TUNE_CA_SCRAMBLED:
				if(streamStarted && clearStatus)
				{
					streamStarted = false;
					
					tuneToService(OTTDrmServicesSuite.SRVC_INDX_CA_SCRAMBLED);
					nextStatus = TUNE_OTT_DRM;

					stall(40*1000);
					timerManager.setWaitTime(30*1000);
				}
			break;

			case TUNE_OTT_DRM:
				if(streamStarted)
				{
					streamStarted = false;

					tuneToService(OTTDrmServicesSuite.SRVC_INDX_OTT_DRM);
					nextStatus = TUNE_STOP;

					stall(40*1000);
					timerManager.setWaitTime(30*1000);
				}
			break;

			case TUNE_STOP:
				if(streamStarted)
				{
					resultStatus = true;
				}
			break;
		}
	}

	public void tuneToService(int chNum)
	{
		try
		{
			TestLog.info("waitTimeComplete(): Tuning to CA service");
			serviceSelector.tuneToChannelByIndex(chNum);
		} 
		catch (IllegalArgumentException e)
		{
			TestLog.info("waitTimeComplete(): !!!!!IllegalArgumentException:" + e.getMessage());
		}
		catch (ServiceNotFoundException e)
		{
			TestLog.info("waitTimeComplete(): !!!!!ServiceNotFoundException:" + e.getMessage());
		} 
		catch (InvalidLocatorException e)
		{
			TestLog.info("waitTimeComplete(): !!!!!InvalidLocatorException:" + e.getMessage());
		} 
		catch (StreamException e)
		{
			TestLog.info("waitTimeComplete(): !!!!!StreamException:" + e.getMessage());
		}
	}
	
	public void execute()
	{
		TestLog.info(className + "INSIDE execute()");

		try
        {
            StreamManager.getInstance().getStream().stop();
			TestLog.info(className + "stream stopped");

			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			playerContext.removeListener(this);
        } 
        catch (StreamException e)
        {
            TestLog.info(className + "!!!!! StreamException:" +e.getMessageId());
			resultStatus= false;
        }
		catch (InvalidParameterException e) 
		{
			TestLog.info(className + "execute(): !!!!!InvalidParameterException:" + e.getMessageId());
		}
		
		stall(10*1000);
	}

	public void unInit() 
	{
		TestLog.info(className + "INSIDE unInit()");
		
		if (streamStopped && /*caStatus &&*/ drmStatus && resultStatus) 
		{
			TestLog.info(className + "<<<< TESTCASE PASSED >>>>");
			setResult(PASS);
		} 
		else 
		{
			TestLog.info( className + "<<<< TESTCASE FAILED >>>>");
			TestLog.info( className + "drmStatus:" +drmStatus+ " streamStopped:" +streamStopped+ " resultStatus:" +resultStatus+ " caStatus:" +caStatus);
			setResult(FAIL);
		}

		serviceSelector = null;
		serviceList 	= null;
		serviceFilter 	= null;
		playerContext 	= null;
	}
	
	public void streamStateChanged(int streamType, int newState)
	{
		TestLog.info(className + "**** streamStateChanged ****");
		TestLog.info("streamType:" + streamType + " newState" + newState);

		if (streamType == StreamType.LIVE && newState == StreamStateListener.STREAM_STARTED) 
		{
			TestLog.info(className + "streamStateChanged() Tuning Successful with no viewing problem");
			//stall(30 * 1000);
		}
	}

	public void notifyVideoGuardStatusChanged(VideoGuardStatusEvent videoGuardStatusEvent) 
	{
		TestLog.info(className + "**** INSIDE notifyVideoGuardStatusChanged ****");
	}
	
	public class CAStatusParentalListener implements CAStatusListener 
	{
		public void caStatusChange(CAStatus caStatus, int purchaseStatus, Locator eventLocator, int notificationType) 
		{
			TestLog.info(className + "**** INSIDE caStatusChange ****");

			TestLog.info("purchaseStatus  				:"+purchaseStatus);
			TestLog.info("notificationType				:"+notificationType);
			TestLog.info("eventLocatorType				:"+eventLocator.getType());
			TestLog.info("caStatus getEventViewingProblem	:"+caStatus.getEventViewingProblem());
			TestLog.info("caStatus getCACardStatus		:"+caStatus.getCACardStatus());
			TestLog.info("caStatus getNumber				:"+caStatus.getCAMessage().getNumber());
		}
	}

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
		TestLog.info(className +"[receivePlayerContextUpdate] streamStateVal:" + streamStateVal);
	
		int streamTypeVal = ((StreamStateEvent)playerContextEvent).getStreamType();
		TestLog.info(className +"[receivePlayerContextUpdate] streamTypeVal:" + streamTypeVal);

		if( (streamStateVal == StreamStateEvent.STREAM_STATE_STARTED) &&
			(streamTypeVal  == StreamStateEvent.STREAM_TYPE_LIVE) )
		{
			streamStarted = true;
		}
		else
		if( (streamStateVal == StreamStateEvent.STREAM_STATE_STOPPED) &&
			(streamTypeVal  == StreamStateEvent.STREAM_TYPE_LIVE) )
		{
			streamStopped = true;
		}
		else
		{
			TestLog.info(className + "[receivePlayerContextUpdate] !!!!! streamStateVal (or) streamTypeVal FAILED");
		}
	}

	public void validateDrmStatusEvent(PlayerContextEvent playerContextEvent)
	{
		int CAMsg = ((CADRMStatusEvent) playerContextEvent).getMessage().getNumber();
		TestLog.info(className + "[receivePlayerContextUpdate] CAMsg:" + CAMsg);
		
		int contentProtectionCode = ((CADRMStatusEvent) playerContextEvent).getContentProtectionScheme();
		TestLog.info(className +"[receivePlayerContextUpdate] contentProtectionCode:" + contentProtectionCode);

		if( (CAMsg == VideoGuardMessage.CLEAR) && 
			(contentProtectionCode == ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_DRM) )
		{	
			TestLog.info(className + "[receivePlayerContextUpdate] Recieved CONTENT_ENCRYPTION_SCHEME_VG_DRM");
			drmStatus = true;
		}

		if( (CAMsg == VideoGuardMessage.CLEAR) && 
			(contentProtectionCode == ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE) )
		{	
			TestLog.info(className + "[receivePlayerContextUpdate] Recieved CONTENT_ENCRYPTION_SCHEME_NONE");
			clearStatus = true;
		}

		if( (CAMsg == VideoGuardMessage.CLEAR) && 
			(contentProtectionCode == ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_CA) )
		{	
			TestLog.info(className + "[receivePlayerContextUpdate] Recieved CONTENT_ENCRYPTION_SCHEME_VG_CA");
			caStatus = true;
		}

		try
		{
			TestLog.info(className + "[receivePlayerContextUpdate] CAMsgText:" + ((CADRMStatusEvent) playerContextEvent).getMessage().getText());
		}
		catch(VideoGuardException e)
		{
			TestLog.info(className + "[receivePlayerContextUpdate] !!!!!VideoGuardException:" +e.getExceptionId());
		}
		catch(Exception e)
		{
			TestLog.info(className + "[receivePlayerContextUpdate] !!!!!Exception:");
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
