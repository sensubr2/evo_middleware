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

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.playercontext.DisplayMessageEvent;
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
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.epg.videoguard.ContentEncryptionScheme;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.epg.droid.SelfPostCAEvents;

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

// Remove smart card
public class OTTDRM_035_HybridManualIntervention extends TestCase implements StreamStateListener, TimerListener, PlayerContextStatusListener
{
	ServiceSelector serviceSelector = new ServiceSelector();
	private ServiceList serviceList = null;
	private boolean resultStatus;
	private boolean caStatus;
	private String className = "OTTDRM_035_HybridManualIntervention: ";
	private PlayerContext playerContext;
	private TimerManager  	timerManager;
	SelfEventPoster selfEventPoster = new SelfEventPoster();

	private int chNum = OTTDrmServicesSuite.SRVC_INDX_CA_SCRAMBLED;
	private boolean isLast;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.info("class Init() Start");
		
		try
		{
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered TimerManager");

			serviceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);

			TestLog.info("SUITE->serviceList size is : " + serviceList.size());
			if (serviceList.size() > 0)
			{
				DVBString dVBString = null;
				DVBService service = null;
				boolean free = false;

				for (int i = 0; i < serviceList.size(); i++)
				{
					try
					{
						service = (DVBService) serviceList.elementAt(i);
						dVBString = service.getName();
						free = service.isFreeCaMode();
						String channelName = dVBString.getString();
						TestLog.info("Channel Name at index "+i+" ====== free:" +free+ "===================>" + channelName);

					} 
					catch (InvalidServiceException e)
					{
						TestLog.info("In TC 2  in PRINT IllegalArgumentException" + e.getMessage());
					}
				}
			}

			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			playerContext = PlayerContextManager.getInstance().getContext(0);
			playerContext.addListener(this);

			stall(20 * 1000);
			timerManager.setWaitTime(15 * 1000);
		} 
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "InvalidParameterException" + e.getMessageId());
		}
		catch (PlayerContextException e)
		{
			TestLog.info(className + "PlayerContextException" + e.getMessageId());
		}
		catch (FeatureNotSupportedException e)
		{
			TestLog.info("In TC 2 FeatureNotSupportedException");
		} 
		catch (InvalidServiceFilterException e)
		{
			TestLog.info("In TC 2 InvalidServiceFilterException");
		}

		return true;
	}

	public void waitTimeComplete()
	{
		TestLog.info("Switching to service");

		try
		{
			serviceSelector.tuneToChannelByIndex(chNum);
			stall(35 * 1000);
		} 
		catch (IllegalArgumentException e)
		{
			TestLog.info(" TUNE IllegalArgumentException" + e.getMessage());
		} 
		catch (ServiceNotFoundException e)
		{
			TestLog.info(" TUNE ServiceNotFoundException" + e.getMessage());
		} 
		catch (InvalidLocatorException e)
		{
			TestLog.info(" TUNE InvalidLocatorException" + e.getMessage());
		} 
		catch (StreamException e)
		{
			TestLog.info(" TUNE StreamException" + e.getMessage());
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
		TestLog.info("IN TEST CASE" + className + "Inside execute()");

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
		
		stall(10 * 1000);
	}

	public void unInit()
	{
		TestLog.info("IN TEST CASE" + className + "Inside unInit");

		if (resultStatus && caStatus) 
		{
			TestLog.info("IN TEST CASE" + className + "<<< PASS >>>");
			setResult(PASS);
		} 
		else 
		{
			TestLog.info("IN TEST CASE" + className + "<<< FAIL >>> caStatus:" +caStatus+ " resultStatus:" +resultStatus);
			setResult(FAIL);
		}

		selfEventPoster.post(SelfPostCAEvents.SELF_POST_CA_CLEAR);

		serviceSelector = null;
		serviceList = null;
		playerContext = null;
	}
	
	public void streamStateChanged(int streamType, int newState)
	{
		TestLog.info("streamType:" + streamType + " newState:" + newState);

		if (streamType == StreamType.LIVE && newState == StreamStateListener.STREAM_STARTED)
		{
			TestLog.info(className + "streamStateChanged() Tuning Successful with no viewing problem");
			//showMessage(" REMOVE SMARTCARD or IP ");

			selfEventPoster.post(SelfPostCAEvents.SELF_POST_CA_INSERT_CARD);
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
		TestLog.info(className +"[validateStreamStateEvent] streamStateVal:" + streamStateVal);
	
		int streamTypeVal = ((StreamStateEvent)playerContextEvent).getStreamType();
		TestLog.info(className +"[validateStreamStateEvent] streamTypeVal:" + streamTypeVal);
	}

	public void validateDrmStatusEvent(PlayerContextEvent playerContextEvent)
	{
		int CAMsg = ((CADRMStatusEvent) playerContextEvent).getMessage().getNumber();
		TestLog.info(className + "[validateDrmStatusEvent] CAMsg:" + CAMsg);

		int contentProtectionCode = ((CADRMStatusEvent) playerContextEvent).getContentProtectionScheme();
		TestLog.info(className +"[validateDrmStatusEvent] contentProtectionCode:" + contentProtectionCode);

		if( (contentProtectionCode == ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_DRM) && (CAMsg == VideoGuardMessage.INSERT_CARD))
		{
			resultStatus = true;
		}

		if((contentProtectionCode == ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE) && (CAMsg == VideoGuardMessage.INSERT_CARD))
		{
			caStatus = true;
		}

		/*try
		{
			String caMsgText = ((CADRMStatusEvent) playerContextEvent).getMessage().getText();
			TestLog.info(className + "[receivePlayerContextUpdate] CAMsgText:" +caMsgText);
		}
		catch(VideoGuardException e)
		{
			TestLog.info(className + "[receivePlayerContextUpdate] !!!!!VideoGuardException:" +e.getExceptionId());
		}
		catch(Exception e)
		{
			TestLog.info(className + "[receivePlayerContextUpdate] !!!!!Exception:");
		}*/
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
