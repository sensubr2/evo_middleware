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
import com.nds.epg.playercontext.ViewingStatusEvent;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.videoguard.CAMessage;

//TODO : need HighParantal Channel
public class PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP  extends TestCase  implements StreamStateListener,PlayerContextStatusListener {
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
	
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
		
	private ViewingStatusEvent viewingStatusEvent = null;
	
	private DVBService service = null;
		
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isMainFirstTimeTuned = false;
	private boolean isPipFirstTimeTuned = false;
	private boolean isPipFirstTimeStopped = false;
	private boolean isGotParantalExceed = false;
	
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][init()] Inside init()");

		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
				
		try {
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
				
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][execute()] Inside execute()");
		
		try {
			
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] Set STB in Normal Parental Rating");
			PIPSuite.changeSTBParentalRating(PIPSuite.STB_DEFALT_PARANTEL_RATING);
			
						
			if(streamManager != null){
				TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			
			if(playerContextManager != null && playerContext != null){
				
				TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] Remove Listener from PlayerContext");
				playerContext.removeListener(this);
				
				if(isPIPTuned){
					TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] Stop PlayerContext");
					playerContext.stop();
				}
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] Inside unInit()");
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		viewingStatusEvent = null;
		service = null;		
		
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] Exit from unInit()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		StreamStateEvent streamStateEvent = null;
		
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		try {
			
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					
					isPIPTuned = true;
					
					if(!isPipFirstTimeTuned){
						isPipFirstTimeTuned = true;
						playerContext.stop();
						stall(PIPSuite.STOP_STALL_TIME);
						
					}
						
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
					
					if(!isPipFirstTimeStopped){
						isPipFirstTimeStopped = true;
						
						try {
			                   
							TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Set STB in Low Parental Rating");
							PIPSuite.setSTBInLowParentalRating();
												        
							TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Get service");
							service = (DVBService) PIPSuite.getService(PIPSuite.HIGH_PARENTALRATING_CHANNEL1);
							
							TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Tune in PIP");
							playerContext.select(service.getServiceLocator());
							
							TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Wait for tune in main");
							stall(PIPSuite.BLOCKED_CHANNEL_TUNE_STALL_TIME);		
						
					} catch (PlayerContextException e) {
						TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
					} catch(Exception e){
		                TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP] Exception : "+e.getMessage());
		            }	
						
					}
					
				}
				
			} else {
				TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}			
			break;
		
		case PlayerContextEventType.EVENT_TYPE_VIEWING_STATUS:
			
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Got ViewingStatusEvent");
			viewingStatusEvent = (ViewingStatusEvent) playerContextEvent;
			
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Got receivePlayerContextUpdate Callback : " + viewingStatusEvent.getType());

			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Current Channel Number : "+ service.getServiceChannelNumber());

			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Get CAMessage");
			CAMessage caMsg = viewingStatusEvent.getCAMessage();

			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] CA Message Number : " + caMsg.getNumber());

			switch (caMsg.getNumber()) {
			case CAMessage.PARENTAL_RATING_EXCEEDED:
				
				if(isGotParantalExceed && isPipFirstTimeTuned){
					isGotParantalExceed = true;
                    setResult(PASS);
					stall(PIPSuite.STALL_CLEAR);
				}
				
				break;
								
			default:
				break;
			}
			
			break;	
			
		default:
			break;
		} 
			
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] PlayerContextException "+e.getMessageId()+" : "+ e.getMessage());
		}
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Is PIP status : "+isPIPTuned);
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}


	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				if(!isMainFirstTimeTuned){
					isMainFirstTimeTuned = true;
					
					TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(this);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] PIP ContextId : "+pipContextId);
								break;
							} else {
								//mainContextId = playerContext.getContextID();
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Main ContextId : "+pipContextId);
							}
						}
						
						TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite.getServiceLocator(3));
						
						TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Get Player Context Failed");
						}
					}
					
				}
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
				
			}
			
		} else {
			TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_028_TuneMainPIPTuneHighParanetalRatingServicePIP][streamStateChanged()] Exit from streamStateChanged()");
	}
	
}