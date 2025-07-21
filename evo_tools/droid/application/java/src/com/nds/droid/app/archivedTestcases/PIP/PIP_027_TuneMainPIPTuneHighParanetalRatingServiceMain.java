package com.nds.droid.app.testcases.PIP;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;

//TODO : need HighParantal Channel

public class PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain extends TestCase  implements StreamStateListener,CAStatusListener,PlayerContextStatusListener{
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
	
	private VideoGuardManager videoGuardManager = null;
	
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
		
	private DVBService service = null;
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isMainFirstTimeTuned = false;
	private boolean isGotParantalExceed = false;
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][init()] Inside init()");

		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
	
		try {
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][execute()] Inside execute()");
				
		try {
			
			TestLog.info("[TuneMainPIPTuneHighParanetalRatingServicePIP][execute()] Set STB in Normal Parental Rating");
			PIPSuite.changeSTBParentalRating(PIPSuite.STB_DEFALT_PARANTEL_RATING);
			
			TestLog.info("[PIP_009_ParentalLockTuneBlockedServiceInMain][execute()] De Register CAStatusListener");
			videoGuardManager.deRegisterCAStatusListener(this);
			
			if(streamManager != null){
				TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][execute()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			
			if(playerContextManager != null && playerContext != null){
				
				TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][execute()] Remove Listener from PlayerContext");
				playerContext.removeListener(this);
				
				if(isPIPTuned){
					TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][execute()] Stop PlayerContext");
					playerContext.stop();
				}
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][execute()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][execute()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][execute()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][unInit()] Inside unInit()");
		
		streamManager = null;
		playerContextManager = null;
		videoGuardManager = null;
		playerContexts = null;
		playerContext = null;
		service = null;
		
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][unInit()] Exit from unInit()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		StreamStateEvent streamStateEvent = null;
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					isPIPTuned = true;
					
					try {
						
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Set STB in Low Parental Rating");
						PIPSuite.setSTBInLowParentalRating();
					
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][init()] Get VideoGuardManager");
						videoGuardManager = VideoGuardManager.getInstance();
						
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Register CA status listener");
						videoGuardManager.registerCAStatusListener(this);
						
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Get service");
						service = (DVBService) PIPSuite.getService(PIPSuite.HIGH_PARENTALRATING_CHANNEL2);
						
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Tune in Main");
						streamManager.tune(service.getServiceLocator(),true);
						
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Wait for tune in main");
						stall(PIPSuite.BLOCKED_CHANNEL_TUNE_STALL_TIME);
											
						
					} catch (InvalidLocatorException e) {
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
					}		
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
					
				}
				
			} else {
				TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}			
			break;
			
		default:
			break;
		} 
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Is PIP status : "+isPIPTuned);
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}


	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				if(!isMainFirstTimeTuned){
					isMainFirstTimeTuned = true;
					
					TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(this);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] PIP ContextId : "+pipContextId);
								break;
							} else {
								//mainContextId = playerContext.getContextID();
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Main ContextId : "+pipContextId);
							}
						}
						
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite.getServiceLocator(PIPSuite.HIGH_PARENTALRATING_CHANNEL1));
						
						TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Get Player Context Failed");
						}
					}
					
				}
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][streamStateChanged()] Exit from streamStateChanged()");
	}
	
	
	public void caStatusChange(CAStatus caStatus, int purchaseStatus,
			EventLocator eventLocator, int notificationType) {

		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][caStatusChange()] Inside caStatusChange()");
		
		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][caStatusChange()] Got caStatusChange Callback : " + notificationType);

		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][caStatusChange()] Current Channel Number : "+ service.getServiceChannelNumber());

		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][caStatusChange()] Get CAMessage");
		CAMessage caMsg = caStatus.getCAMessage();

		TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][caStatusChange()] CA Message Number : " + caMsg.getNumber());

		switch (caMsg.getNumber()) {
		case CAMessage.PARENTAL_RATING_EXCEEDED:
			
			if(!isGotParantalExceed){
				isGotParantalExceed = true;
				TestLog.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][caStatusChange()] Got CA Status as Channel parental rating exceeded");
				
				setResult(PASS);
						
				stall(PIPSuite.STALL_CLEAR);
			}
			break;
			
		
			
		default:
			break;
		}
		
		TestLog
				.info("[PIP_027_TuneMainPIPTuneHighParanetalRatingServiceMain][caStatusChange()] Exit from caStatusChange()");
	
		
	}

}