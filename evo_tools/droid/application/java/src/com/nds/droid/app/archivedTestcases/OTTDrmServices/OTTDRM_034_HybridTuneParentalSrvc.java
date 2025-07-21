package com.nds.droid.app.testcases.OTTDrmServices;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.ParentalLock.ParentalLockSuite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.epg.videoguard.ContentEncryptionScheme;

public class OTTDRM_034_HybridTuneParentalSrvc extends TestCase implements StreamStateListener, PlayerContextStatusListener 
{
	private ServiceSelector serviceSelector = null;
	private String 			className = "OTTDRM_034_HybridTuneParentalSrvc: ";
	private PlayerContext 	playerContext;
	private boolean 		blockedServiceCaught;
	private boolean 		parentalServiceCaught;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		boolean status = false;
		TestLog.info("INSIDE Init()");
		
		try 
		{
			serviceSelector = new ServiceSelector();
		
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "init(): Registered STREAM_STATE_LISTENER");

			playerContext = PlayerContextManager.getInstance().getContext(0);
			playerContext.addListener(this);
			TestLog.info(className + "init(): Registered playerContext");

			status = true;
		}
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "init(): !!!!!InvalidParameterException:" + e.getMessageId());
		}
		catch (PlayerContextException e)
		{
			TestLog.info(className + "init(): !!!!!PlayerContextException:" + e.getMessageId());
		}

		if(status)
		{
			try 
			{
				serviceSelector.tuneToChannelByIndex(OTTDrmServicesSuite.SRVC_INDX_CA_PARENTAL);
				TestLog.info("init(): Tuning to parental services");
			} 
			catch (IllegalArgumentException e) 
			{
				TestLog.info(className + "init(): !!!!!IllegalArgumentException:" + e.getMessage());
			} 
			catch (ServiceNotFoundException e)
			{
				TestLog.info(className + "init(): !!!!!ServiceNotFoundException:" + e.getMessage());
			} 
			catch (InvalidLocatorException e) 
			{
				TestLog.info(className + "init(): !!!!!InvalidLocatorException:" + e.getMessage());
			} 
			catch (StreamException e)
			{
				TestLog.info(className + "init(): !!!!!StreamException:" + e.getMessage());
			}
			stall(30 * 1000);
		}
		else
			TestLog.info(className + "!!!!! init() FAILED");
		
		return true;
	}

	public void execute()
	{
		TestLog.info("INSIDE execute()");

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
        }
		catch (InvalidParameterException e) 
		{
			TestLog.info(className + "execute(): !!!!!InvalidParameterException:" + e.getMessageId());
		}

		stall(10 * 1000);
	}

	public void unInit()
	{
		TestLog.info(className + "INSIDE unInit()");
		
		if (/*blockedServiceCaught &&*/ parentalServiceCaught)
		{
			TestLog.info(className + "<<<< TESTCASE PASSED >>>>");
			setResult(PASS);
		} 
		else 
		{
			TestLog.info( className + "<<<< TESTCASE FAILED >>>>");
			setResult(FAIL);
		}

		serviceSelector = null;
		playerContext = null;
	}

	public void streamStateChanged(int streamType, int newState)
	{
		TestLog.info("***** INSIDE receivePlayerContextUpdate *****");
		TestLog.info("streamType:" + streamType + " newState:" + newState);

		if (streamType == StreamType.LIVE && newState == StreamStateListener.STREAM_STARTED)
		{
			TestLog.info(className + "streamStateChanged() Tuning Successful with no viewing problem");
			//stall(30 * 1000);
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

		if( (streamStateVal != StreamStateEvent.STREAM_STATE_STARTED) ||
			(streamTypeVal  != StreamStateEvent.STREAM_TYPE_LIVE) )
		{
			TestLog.info(className + "[validateStreamStateEvent] !!!!! streamStateVal (or) streamTypeVal FAILED");
		}
	}

	public void validateDrmStatusEvent(PlayerContextEvent playerContextEvent)
	{
		int VgdrmCode = ((CADRMStatusEvent) playerContextEvent).getMessage().getNumber();
		TestLog.info(className + "[validateDrmStatusEvent] CAMsg:" + VgdrmCode);

		int contentProtectionCode = ((CADRMStatusEvent) playerContextEvent).getContentProtectionScheme();
		TestLog.info(className +"[validateDrmStatusEvent] contentProtectionCode:" + contentProtectionCode);

		/*if (VgdrmCode == VideoGuardMessage.CHANNEL_BLOCKED)// && contentProtectionCode == ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_CA)
		{
			blockedServiceCaught = true;
		}
		else*/
		if (VgdrmCode == VideoGuardMessage.PARENTAL_RATING_EXCEEDED)// && contentProtectionCode == ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_CA)
		{
			parentalServiceCaught = true;
		}
		else
			TestLog.info(className + "[validateDrmStatusEvent] !!!!!VgdrmCode or contentProtectionCode FAILED");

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
