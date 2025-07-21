package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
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
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.RecordReasonCode;

/**
 * @author chandrababuk
 *
 */
public class PIP_026_DisableEnablePVR extends TestCase  implements StreamStateListener,TimerListener,PlayerContextStatusListener {

	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
	private TimerManager timerManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private Service mainService = null;
	private Service pipService = null;
		
	private boolean isMainTuned = false;
	private boolean isPIPTuned = false;
	private boolean isFirstTimeMainTuned = false;
	private boolean isFirstTimePIPTuned = false;
	private boolean isPVRDisable = false;
	
	
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_026_DisableEnablePVR][init()] Inside init()");

		TestLog.info("[PIP_026_DisableEnablePVR][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		try {
			
			TestLog.info("[PIP_026_DisableEnablePVR][init()] Register Listener with Stream State Listener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			mainService = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			
			TestLog.info("[PIP_026_DisableEnablePVR][init()] Tune in Main");
			streamManager.tune(mainService.getServiceLocator());
			
			TestLog.info("[PIP_026_DisableEnablePVR][init()] Wait for Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
			
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_026_DisableEnablePVR][init()] Tune to service failed. InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_026_DisableEnablePVR][init()] Tune to service failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_026_DisableEnablePVR][init()] Register Listener failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_026_DisableEnablePVR][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_026_DisableEnablePVR][execute()] Inside execute()");
		
		
		if(!isPIPTuned && !isMainTuned){
			
			try {
				TestLog.info("[PIP_026_DisableEnablePVR][execute()] Enable PVR fuctionality ");
				streamManager.enableStreams(true, RecordReasonCode.USER_REQUESTED, StreamManager.ENABLED_TYPE_ALL);
				
				isPVRDisable = false;
				
				TestLog.info("[PIP_026_DisableEnablePVR][execute()] Tune in main");
				streamManager.tune(mainService.getServiceLocator());
				
				TestLog.info("[PIP_026_DisableEnablePVR][execute()] Wait for tune in main ");
				stall(PIPSuite.TUNE_STALL_TIME * 2);
				
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_026_DisableEnablePVR][execute()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
			} catch (StreamException e) {
				TestLog
				.info("[PIP_026_DisableEnablePVR][execute()] StreamException : "+e.getMessageId()+" : "+e.getMessage());
			} catch (InvalidLocatorException e) {
				TestLog.info("[PIP_026_DisableEnablePVR][execute()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
			}			
			
		}
				
		TestLog.info("[PIP_026_DisableEnablePVR][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_026_DisableEnablePVR][unInit()] Inside unInit()");
		
		if(isPVRDisable){
			TestLog.info("[PIP_026_DisableEnablePVR][unInit()] Enable PVR fuctionality");
			try {
				streamManager.enableStreams(true, RecordReasonCode.USER_REQUESTED, StreamManager.ENABLED_TYPE_ALL);
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_026_DisableEnablePVR][unInit()] InvalidParameterException : "+e.getMessageId());
			}
		}
		
		streamManager = null;
		timerManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		mainService = null;
		pipService = null;
		
		TestLog.info("[PIP_026_DisableEnablePVR][unInit()] Exit from unInit()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_026_DisableEnablePVR][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		try {
		
			TestLog.info("[PIP_026_DisableEnablePVR][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
			
			switch (playerContextEvent.getType()) {
							
				case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
					TestLog.info("[PIP_026_DisableEnablePVR][receivePlayerContextUpdate()] Got StreamStateEvent");
					streamStateEvent = (StreamStateEvent) playerContextEvent;
					TestLog.info("[PIP_026_DisableEnablePVR][receivePlayerContextUpdate()] StreamState : "+streamStateEvent.getState()+"StramType : " +streamStateEvent.getStreamType());
					if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
						
						if(streamStateEvent.getState() == StreamState.STREAM_STATE_STARTED){
							
							if(!isFirstTimePIPTuned){
								isPIPTuned = true;
								
								TestLog.info("[PIP_026_DisableEnablePVR][receivePlayerContextUpdate()] Disable PVR functionality");
								streamManager.enableStreams(false, RecordReasonCode.USER_REQUESTED, StreamManager.ENABLED_TYPE_ALL);
								
								isPVRDisable = true;
								
								TestLog.info("[PIP_026_DisableEnablePVR][receivePlayerContextUpdate()] Wait of disable PVR functionality");
								stall(PIPSuite.PVR_DISABLE_STALL_TIME);
																
								isFirstTimePIPTuned = true;
								
							} else {
								isPIPTuned = true;
								timerManager = TimerManager.getInstace();
								timerManager.registerTimerListener(this);
								stall(PIPSuite.PVR_ENABLE_STALL_TIME);
								timerManager.setWaitTime(5*1000);
							}
												
						} else if (streamStateEvent.getState() == StreamState.STREAM_STATE_STOPPED){
							isPIPTuned = false;
						}
						
					}					
					
					break;	
			
				default:
					break;
			} 
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_026_DisableEnablePVR][receivePlayerContextUpdate()] Enable Streams failed. InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
		}
		TestLog.info("[PIP_026_DisableEnablePVR][receivePlayerContextUpdate()] Is PIP Tuned Status : "+isPIPTuned);
		TestLog.info("[PIP_026_DisableEnablePVR][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}


	public void streamStateChanged(int streamType, int newState) {
		TestLog
			.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		 
		if(streamType == StreamType.LIVE){
			
			if(newState == StreamStateListener.STREAM_STARTED){
				
				
				
				if(!isFirstTimeMainTuned){
					isMainTuned = true;
					//isTuned = true;
					TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					
					//create MainWindow Context
					try {
						TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Get playerContexts");
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Get Player Context Failed");
						}
					}
					
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
						
						playerContext = playerContexts[index];
						
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Add Listener with PIP PlayerContext");
							playerContext.addListener(this);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] PIP ContextId : "+pipContextId);
							break;
						} else {
							//mainContextId = playerContext.getContextID();
							TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] No PIP PlayerContext");
						}
					}

					try {
						
						pipService = PIPSuite.getService(PIPSuite.PIP_CHANNEL);
						
						TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Tune to Locator in PIP Window");
						playerContext.select(pipService.getServiceLocator());
						
						TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Waiting for tune in PIP");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
							TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Select ServiceLocator Operation failed");
						}
					}
					
					isFirstTimeMainTuned = true;
					
				} else {
					isMainTuned = true;
					try {
						TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Tune to Locator in PIP Window");
						playerContext.select(pipService.getServiceLocator());
						
						TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Waiting for tune in PIP");
						stall(PIPSuite.TUNE_STALL_TIME);
					} catch (PlayerContextException e) {
						TestLog.info("[PIP_014_StandbyMainPIPInLive][execute()] Select failed. PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
					}
					
				}
					
				
			} else if(newState == StreamStateListener.STREAM_STOPPED){
				isMainTuned = false;
			}
			
		}
		
		TestLog.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Is Main Tuned Status : "+isMainTuned);

		TestLog
			.info("[PIP_026_DisableEnablePVR][streamStateChanged()] Exit from streamStateChanged()");
	}

	public void waitTimeComplete() {
		
		if(isMainTuned && isPIPTuned){
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
		try {
			
			if(timerManager != null){
				timerManager.deRegisterTimerListener(this);
			}
			
			TestLog.info("[PIP_026_DisableEnablePVR][waitTimeComplete()] De Register StreamTuneStateListener,StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this); 
			
			if(isPVRDisable){
				TestLog.info("[PIP_026_DisableEnablePVR][waitTimeComplete()] Enable PVR fuctionality");
				streamManager.enableStreams(true, RecordReasonCode.USER_REQUESTED, StreamManager.ENABLED_TYPE_ALL);
				isPVRDisable = false;
			}
		
			if(isMainTuned){
				TestLog.info("[PIP_026_DisableEnablePVR][waitTimeComplete()] Stop stream");
				streamManager.getStream().stop();
			}
			
			TestLog.info("[PIP_026_DisableEnablePVR][waitTimeComplete()] Get PIP PlayerContext");
			playerContext = playerContextManager.getContext(pipContextId);
			
			if(playerContextManager != null && playerContext != null){
				
				TestLog.info("[PIP_026_DisableEnablePVR][waitTimeComplete()] Remove Listener from Player Context");
				playerContext.removeListener(this);
				
				if(isPIPTuned){
					TestLog.info("[PIP_026_DisableEnablePVR][waitTimeComplete()] Stop PIP Player Context");
					playerContext.stop();
				}
				
			}
			  
				
		} catch (InvalidParameterException e) {
				TestLog.info("[PIP_026_DisableEnablePVR][waitTimeComplete()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_026_DisableEnablePVR][waitTimeComplete()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_026_DisableEnablePVR][waitTimeComplete()] StreamException : "+e.getMessageId()+" : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
	}

}