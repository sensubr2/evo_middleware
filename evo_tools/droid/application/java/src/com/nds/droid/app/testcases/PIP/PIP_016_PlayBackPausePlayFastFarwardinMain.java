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
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

public class PIP_016_PlayBackPausePlayFastFarwardinMain extends TestCase implements StreamStateListener,StreamSpeedListener,PlayerContextStatusListener{
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private PlayerContext playerContextbeforePBPause = null;
	private PlayerContext playerContextafterPBPause = null;
		
	private XTVEventFilter xtvEventFilter = null;
	private XTVEventList xtvEventList = null;
	private XTVEvent xtvEvent = null;
	
	private boolean isPIPTuned = false;
	private boolean isPBPlayBackStarted = false;
	private boolean isPBForwardStarted = false;
	private boolean isPlayBackStarted = false;
	
	private int mainContextId = -1;
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][init()] Inside init()");
		streamManager = StreamManager.getInstance();

		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
						
		try {
			TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][init()] Wait for Tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][execute()] Inside execute()");
		
		try{
			
			TestLog.info("[PIP_016_DisableEnablePVR][execute()] De Register StreamStateListener StreamSpeedListener");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this); 
			streamManager.deRegisterListener(StreamListener.STREAM_SPEED_LISTENER, this); 
						
			if(isPlayBackStarted){
				TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][execute()] Stop main stream");
				streamManager.getStream().stop();
				stall(PIPSuite.STOP_STALL_TIME);
				
			}
			
			if(playerContext != null){
				
				TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][execute()] Remove Listener from Player Context");
				playerContext.removeListener(this);
				
				if(isPIPTuned){
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
				
			}
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][execute()] InvalidParameterException:  "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][execute()] StreamException:  "+e.getMessageId()+" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][execute()] PlayerContextException:  "+e.getMessageId()+" : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][unInit()] Inside unInit()");
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		playerContextbeforePBPause = null;
		playerContextafterPBPause = null;
		xtvEventFilter = null;
		xtvEventList = null;
		xtvEvent = null;
				
		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][unInit()] Exit from unInit()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if((streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED) && (streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE)){
				if(!isPIPTuned){
					try {
						isPIPTuned = true;
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Creating XtvEventFilter");
						xtvEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
						
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Set filter with record type");
						xtvEventFilter.setXTVFilterType(XTVFilterType.RECORD);
						
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Get xtvEventList");
						xtvEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(xtvEventFilter,XTVSortType.EVENT_START_TIME);
					
						
						TestLog.debug("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] xtvEventList size : " + xtvEventList.size());
						
						if (xtvEventList.size() > 0) {
							
							TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Get xtvEvent");
							xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
							
							TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Event Name : "+xtvEvent.getName());
							TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Event Duration : "+xtvEvent.getEventDuration());
							
							// playback started
							TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Start playback");
							streamManager.playback((XTVEventLocator) xtvEvent.getEventLocator(), 0);
														
							TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Wait for playback");
							stall(PIPSuite.PLAYBACK_STALL_TIME);	
							
						}
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] InvalidParameterException:  "+e.getMessageId()+" : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] BookingException:  "+e.getMessageId()+" : "+e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] StreamException:  "+e.getMessageId()+" : "+e.getMessage());
					} catch (Exception e) {
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Exception:  "+e.getMessage());
					}
				}
				
			} else {
				isPIPTuned = false;
			}
			
			break;
			
		default:
			break;
		} 
		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}
	

	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Inside streamStateChanged()");
		
		if(streamType == StreamType.LIVE){
			if(newState == StreamStateListener.STREAM_STARTED){
				//isTuned = true;
				playerContextManager = PlayerContextManager.getInstance();
				TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Create playerContextManager");
				
				//create MainWindow Context
				try {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Create MainWindow Context");
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Get Player Context Failed");
					}
				}
				
				//create PIP context
				for(int index = 0; index < playerContexts.length; index++){
					
					playerContext = playerContexts[index];
					
					if(!playerContext.isPrimary()){
						playerContext.addListener(this);
						pipContextId = playerContext.getContextID();
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] PIP ContextId : "+pipContextId);
						//break;
					} else if(playerContext.isPrimary()){
						mainContextId = playerContext.getContextID();
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Main ContextId : "+mainContextId);
						//break;
					}
				}

				try {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Tune to Locator in PIP Window");
					playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
						TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Operation failed");
					}
				}
							
				TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Waiting for tune in PIP");
				stall(PIPSuite.TUNE_STALL_TIME);
			} else {
				//setResult(FAIL);
			}
			
		} else if(streamType == StreamType.PLAYBACK){
			if(newState == StreamStateListener.STREAM_STARTED){				
				isPlayBackStarted = true;
				
				try {
					
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Register Listener with StreamSpeedListener");
					streamManager.registerListener(StreamSpeedListener.STREAM_SPEED_LISTENER, this);
					
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Setting speed to ZERO");
					streamManager.getStream().setSpeed(0);
					
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Wait for live pause");
					stall(PIPSuite.LIVE_PAUSE_STALL_TIME);
					
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Get PIP PlayerContext");
					playerContextbeforePBPause = playerContextManager.getContext(pipContextId);
					
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (StreamException e) {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (PlayerContextException e) {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] PlayerContextException "+e.getMessageId()+" : "+ e.getMessage());
				}
				
			} else if(newState == StreamStateListener.STREAM_PAUSED){
				TestLog
						.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamStateChanged()] Testing is passed in streamstate change");
				//setResult(PASS);
				isPlayBackStarted = true;
			} else {
				//setResult(FAIL);
			}
		} else {
			//setResult(FAIL);
		}
				
	}
	
	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog
				.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] Inside streamSpeedChanged()");
		TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] streamType: " + streamType + "newSpeed: " + newSpeed);

		if(streamType == StreamType.PLAYBACK){
			
			if (isPlayBackStarted && (newSpeed == 0)) {
				TestLog
						.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] Paused on PB");
				TestLog
						.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] Setting speed to 1000");
				try {
					streamManager.getStream().setSpeed(1000);
					isPBPlayBackStarted = true;
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (StreamException e) {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
				}
		
				TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] Wait for pause");
				stall(PIPSuite.LIVE_PAUSE_PLAY_STALL_TIME);
				
			} else {
				TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] Paused on PB failed");
				setResult(FAIL);
			}
			
			if (isPBPlayBackStarted && (newSpeed == 1000)) {
				TestLog
						.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] PlayBack on PB");
				TestLog
						.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] Setting speed to 2000");
				try {
					streamManager.getStream().setSpeed(2000);
					isPBForwardStarted = true;
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (StreamException e) {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
				}
		
				TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] Wait for rewind");
				stall(PIPSuite.LIVE_PAUSE_PLAY_STALL_TIME);
				
			} else {
				TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] PlayBack on PB failed");
				setResult(FAIL);
			}
			
			
			if (isPBForwardStarted && (newSpeed == 2000)) {
				TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] FastForward on PB");
				try {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] Get PIP PlayerContext");
					playerContextafterPBPause = playerContextManager.getContext(pipContextId);
				} catch (PlayerContextException e) {
					TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
				}
				if(PIPSuite.comparePlayerContexts(playerContextbeforePBPause, playerContextafterPBPause)){
					setResult(PASS);
					stall(0);
				} else {
					setResult(FAIL);
				}
				
			} else {
				TestLog.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] FastForward on PB failed");
				setResult(FAIL);
			}
		
		}
	
		TestLog
		.info("[PIP_016_PlayBackPausePlayFastFarwardinMain][streamSpeedChanged()] Exit from streamSpeedChanged()");
		
	}

}






