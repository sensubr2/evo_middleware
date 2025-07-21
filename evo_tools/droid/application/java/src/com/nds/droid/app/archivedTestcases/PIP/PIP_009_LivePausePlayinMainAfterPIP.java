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
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemStatus;

/**
 * @author chandrababuk
 *
 */
public class PIP_009_LivePausePlayinMainAfterPIP extends TestCase implements StreamStateListener,StreamSpeedListener,PlayerContextStatusListener,TimerListener,StreamRBListener {

	private StreamManager streamManager = null;
	private TimerManager timerManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	private PlayerContext playerContextbeforeRBPause = null;
	private PlayerContext playerContextafterRBPause = null;
	
	private boolean isMainTuned = true;
	private boolean isPIPTuned = false;
	private boolean isFirstTimePipTuned = false;
	private boolean isLivePaused = false;
	private boolean isRBPlayBackStarted = false;
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][init()] Inside init()");

		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] Register Listener with StreamSpeedListener");
			streamManager.registerListener(StreamSpeedListener.STREAM_SPEED_LISTENER, this);
			
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
			
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][init()] Wait for Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
			
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] Inside execute()");
		
		try {
			
			if(timerManager != null){
				TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] De Register TimerListener");
				timerManager.deRegisterTimerListener(this);
			}
			
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] De Register StreamStateListener,RbListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(StreamListener.RB_LISTENER, this);
			streamManager.deRegisterListener(StreamSpeedListener.STREAM_SPEED_LISTENER, this);
			
			if(isMainTuned){
				TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			
			
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] Get PIP PlayerContext");
			playerContext = playerContextManager.getContext(pipContextId);
			
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] Remove Listener from Player Context");
			playerContext.removeListener(this);
			
			if(isPIPTuned){
				TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] Stop PIP Player Context");
				playerContext.stop();
			}
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] InvalidParameterException : " + e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		}
		
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][unInit()] Inside unInit()");
		
		
		
		streamManager = null;
		timerManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		playerContextbeforeRBPause = null;
		playerContextafterRBPause = null;
				
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][unInit()] Exit from unInit()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		StreamStateEvent streamStateEvent  = null;
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		if(playerContextEvent.getType() == PlayerContextEventType.EVENT_TYPE_STREAM_STATE ){
			
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamState.STREAM_STATE_STARTED){
					isPIPTuned = true;
					
					if(!isFirstTimePipTuned){
						isFirstTimePipTuned = true;
						
						try {
							timerManager = TimerManager.getInstace();
							timerManager.registerTimerListener(this);
						} catch (InvalidParameterException e) {
							TestLog
									.info("[PIP_009_LivePausePlayinMainAfterPIP][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId());
						}
						
						stall(PIPSuite.WAIT_FOR_RB_CHECK_TIME);
						timerManager.setWaitTime(PIPSuite.STALL_FOR_RB_CHECK_TIME);
					}
				
				} else if(streamStateEvent.getState() == StreamState.STREAM_STATE_STOPPED ){
					isPIPTuned = false;
				}
				
			}
			
		}
		
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][receivePlayerContextUpdate()] Is PIP Tuned Status : "+isPIPTuned);
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}
	
	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog
				.info("[PIP_009_LivePausePlayinMainAfterPIP][streamSpeedChanged()] Inside streamSpeedChanged()");
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamSpeedChanged()] streamType: " + streamType + "newSpeed: " + newSpeed);
		isMainTuned = true;
		if(streamType == StreamType.RB_PLAYBACK){
			
			if (isLivePaused && (newSpeed == 0)) {
				TestLog
						.info("[PIP_009_LivePausePlayinMainAfterPIP][streamSpeedChanged()] Paused on RB");
				TestLog
						.info("[PIP_009_LivePausePlayinMainAfterPIP][streamSpeedChanged()] Setting speed to 1000");
				try {
					streamManager.getStream().setSpeed(1000);
					isRBPlayBackStarted = true;
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamSpeedChanged()] Set speed failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (StreamException e) {
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamSpeedChanged()] Set speed or get Stream failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
				}
		
				TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamSpeedChanged()] Wait for pauseplay");
				stall(PIPSuite.LIVE_PAUSE_PLAY_STALL_TIME);
				
			} else {
				TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamSpeedChanged()] Paused on RB failed");
				setResult(FAIL);
			}
			
			if (isRBPlayBackStarted && (newSpeed == 1000)) {
				
				TestLog	.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Stream Started");
				try {
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Get PIP PlayerContext");
					playerContextafterRBPause = playerContextManager.getContext(pipContextId);
				} catch (PlayerContextException e) {
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Get Context failed. PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
				}
				
				if(PIPSuite.comparePlayerContexts(playerContextbeforeRBPause, playerContextafterRBPause)){
					setResult(PASS);
				} else {
					setResult(FAIL);
				}
				
			} else {
				TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamSpeedChanged()] Paused on RB failed");
				setResult(FAIL);
			}
			
		} else {
			setResult(FAIL);
		}
		
		
		TestLog
				.info("[PIP_009_LivePausePlayinMainAfterPIP][streamSpeedChanged()] Exit from streamSpeedChanged()");
	}
	
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Inside streamStateChanged()");
		TestLog
				.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] StreamType: " + streamType+ "NewState: " + newState);

		if(streamType == StreamType.LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
								
				TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Get PlaterContext Manager");
				playerContextManager = PlayerContextManager.getInstance();
				TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Create playerContextManager");
				
				//create MainWindow Context
				try {
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Get Player Context Failed");
					}
				}
				
				//create PIP context
				for(int index = 0; index < playerContexts.length; index++){
					
					playerContext = playerContexts[index];
					
					if(!playerContext.isPrimary()){
						TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Add Listener with PIP PlayerContext");
						playerContext.addListener(this);
						pipContextId = playerContext.getContextID();
						TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] PIP ContextId : "+pipContextId);
						break;
					} else {
						//mainContextId = playerContext.getContextID();
						TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] No PIP PlayerContext");
					}
				}

				try {
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Tune to Locator in PIP Window");
					playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
						TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Select ServiceLocator Operation failed");
					}
				}
				
				TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Wait for tune in pip");
				stall(PIPSuite.TUNE_STALL_TIME);
				
			
			} else if(newState == StreamState.STREAM_STATE_STOPPED ){
				isMainTuned = false;
			}
		} else {
			setResult(FAIL);
		}
					
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][streamStateChanged()] Exit from streamStateChanged()");
	}

	public void waitTimeComplete() {
		
		try {
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][waitTimeComplete()] Register Listener with StreamRBListener");
			streamManager.registerListener(StreamRBListener.RB_LISTENER,this);
			
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][waitTimeComplete()] Requsting for RBStatus");
			SystemManager.getInstance().requestSystemStatus(SystemStatus.REVIEW_BUFFER);
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][waitTimeComplete()] InvalidLocatorException : "+e.getMessageId());
		}
		
	}
	
	public void rbStateChanged(int newState) {
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] Inside rbStateChanged()");
		
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] NewState : "+ newState + " Pip Tuned Status : "+isPIPTuned);
		if(newState == StreamRBListener.RB_STARTED){
			if(isPIPTuned){
				//setResult(PASS);
				try {
					
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] Setting speed to ZERO");
					streamManager.getStream().setSpeed(0);
					
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] Wait for live pause");
					stall(PIPSuite.LIVE_PAUSE_STALL_TIME);
					
					TestLog.info("[StreamRBListenerImpl][rbStateChanged()] Get PIP PlayerContext");
					playerContextbeforeRBPause = playerContextManager.getContext(pipContextId);
				
					isLivePaused = true;
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (StreamException e) {
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (PlayerContextException e) {
					TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] PlayerContextException "+e.getMessageId()+" : "+ e.getMessage());
				}
				
				
			} else {
				TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] Checking condition NewState is : "+newState);
				//setResult(FAIL);
			}
		} else {
			TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] NewState is : "+newState);
			//setResult(FAIL);
		}
				
		TestLog.info("[PIP_009_LivePausePlayinMainAfterPIP][rbStateChanged()] Exit from rbStateChanged()");
	}
}
