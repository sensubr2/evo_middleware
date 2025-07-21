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

public class PIP_014_PlayBackPausePlayinMain  extends TestCase implements StreamStateListener,PlayerContextStatusListener,StreamSpeedListener{
	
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
	private boolean isPlayBackStarted = false;
	
	private int mainContextId = -1;
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_014_PlayBackPausePlayinMain][init()] Inside init()");
		streamManager = StreamManager.getInstance();

		TestLog.info("[PIP_014_PlayBackPausePlayinMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
						
		try {
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][init()] Wait for Tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_014_PlayBackPausePlayinMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_014_PlayBackPausePlayinMain][execute()] Inside execute()");
		
		try{
			
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][unInit()] De Register StreamStateListener StreamSpeedListener");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this); 
			streamManager.deRegisterListener(StreamListener.STREAM_SPEED_LISTENER, this); 
						
			if(isPlayBackStarted){
				TestLog.info("[PIP_014_PlayBackPausePlayinMain][execute()] Stop main stream");
				streamManager.getStream().stop();
				stall(PIPSuite.STOP_STALL_TIME);
				
			}
			
			if(playerContext != null){
				
				TestLog.info("[PIP_014_PlayBackPausePlayinMain][execute()] Remove Listener from Player Context");
				playerContext.removeListener(this);
				
				if(isPIPTuned){
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
				
			}
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][execute()] InvalidParameterException:  "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][execute()] StreamException:  "+e.getMessageId()+" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][execute()] PlayerContextException:  "+e.getMessageId()+" : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_014_PlayBackPausePlayinMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_014_PlayBackPausePlayinMain][unInit()] Inside unInit()");
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		playerContextbeforePBPause = null;
		playerContextafterPBPause = null;
		xtvEventFilter = null;
		xtvEventList = null;
		xtvEvent = null;
				
		TestLog.info("[PIP_014_PlayBackPausePlayinMain][unInit()] Exit from unInit()");
	}
	
	
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Inside streamStateChanged()");
		
		if(streamType == StreamType.LIVE){
			if(newState == StreamStateListener.STREAM_STARTED){
				//isTuned = true;
				playerContextManager = PlayerContextManager.getInstance();
				TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Create playerContextManager");
				
				//create MainWindow Context
				try {
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Create MainWindow Context");
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Get Player Context Failed");
					}
				}
				
				//create PIP context
				for(int index = 0; index < playerContexts.length; index++){
					
					playerContext = playerContexts[index];
					
					if(!playerContext.isPrimary()){
						playerContext.addListener(this);
						pipContextId = playerContext.getContextID();
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] PIP ContextId : "+pipContextId);
						//break;
					} else if(playerContext.isPrimary()){
						mainContextId = playerContext.getContextID();
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Main ContextId : "+mainContextId);
						//break;
					}
				}

				try {
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Tune to Locator in PIP Window");
					playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Operation failed");
					}
				}
							
				TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Waiting for tune in PIP");
				stall(PIPSuite.TUNE_STALL_TIME);
			} else {
				//setResult(FAIL);
			}
			
		} else if(streamType == StreamType.PLAYBACK){
			if(newState == StreamStateListener.STREAM_STARTED){				
				isPlayBackStarted = true;
				try {
					
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Register Listener with StreamSpeedListener");
					streamManager.registerListener(StreamSpeedListener.STREAM_SPEED_LISTENER, this);
					
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Setting speed to ZERO");
					streamManager.getStream().setSpeed(0);
					
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Wait for live pause");
					stall(PIPSuite.LIVE_PAUSE_STALL_TIME);
					
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Get PIP PlayerContext");
					playerContextbeforePBPause = playerContextManager.getContext(pipContextId);
					
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (StreamException e) {
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (PlayerContextException e) {
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] PlayerContextException "+e.getMessageId()+" : "+ e.getMessage());
				}
			} else if(newState == StreamStateListener.STREAM_PAUSED){
				TestLog
						.info("[PIP_014_PlayBackPausePlayinMain][streamStateChanged()] Testing is passed in streamstate change");
				isPlayBackStarted = true;
			} else {
				//setResult(FAIL);
			}
		} else {
			setResult(FAIL);
		}
				
	}
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if((streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED) && (streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE)){
				
				
				if(!isPIPTuned){
					try {
						isPIPTuned = true;
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Creating XtvEventFilter");
						xtvEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
						
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Set filter with record type");
						xtvEventFilter.setXTVFilterType(XTVFilterType.RECORD);
						
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Get xtvEventList");
						xtvEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(xtvEventFilter,XTVSortType.EVENT_START_TIME);
					
						
						TestLog.debug("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] xtvEventList size : " + xtvEventList.size());
						
						if (xtvEventList.size() > 0) {
							
							TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Get xtvEvent");
							xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
							
							TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Event Name : "+xtvEvent.getName());
							TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Event Duration : "+xtvEvent.getEventDuration());
							
							// playback started
							TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Start playback");
							streamManager.playback((XTVEventLocator) xtvEvent.getEventLocator(), 0);
														
							TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Wait for playback");
							stall(PIPSuite.PLAYBACK_STALL_TIME);	
							
						}
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] InvalidParameterException:  "+e.getMessageId()+" : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] BookingException:  "+e.getMessageId()+" : "+e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] StreamException:  "+e.getMessageId()+" : "+e.getMessage());
					} catch (Exception e) {
						TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Exception:  "+e.getMessage());
					}
				}
				
			} else {
				//isPIPTuned = false;
			}
			
			break;
			
		default:
			break;
		} 
		TestLog.info("[PIP_014_PlayBackPausePlayinMain][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}
	
	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog
				.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] Inside streamSpeedChanged()");
		TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] streamType: " + streamType + "newSpeed: " + newSpeed);

		if(streamType == StreamType.PLAYBACK){
			
			if (newSpeed == 0) {
				TestLog
						.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] Paused on PB");
				TestLog
						.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] Setting speed to 1000");
				try {
					streamManager.getStream().setSpeed(1000);
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] Set speed failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (StreamException e) {
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] Set speed or get Stream failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
				}
		
				TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] Wait for pauseplay");
				stall(PIPSuite.LIVE_PAUSE_PLAY_STALL_TIME);
				
			}  else {
				TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] Paused on PB failed");
				setResult(FAIL);
			}
			
			if (isPlayBackStarted && (newSpeed == 1000)) {
				TestLog
						.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] PlayBack on PB");
				
				try {
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] Get PIP PlayerContext");
					playerContextafterPBPause = playerContextManager.getContext(pipContextId);
				} catch (PlayerContextException e) {
					TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
				}
				if(PIPSuite.comparePlayerContexts(playerContextbeforePBPause, playerContextafterPBPause)){
					setResult(PASS);
					stall(0);
				} else {
					setResult(FAIL);
				}
				
				
			} else {
				TestLog.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] PlayBack on PB failed");
				setResult(FAIL);
			}
			
		} else {
			setResult(FAIL);
		}
		
		
		TestLog
				.info("[PIP_014_PlayBackPausePlayinMain][streamSpeedChanged()] Exit from streamSpeedChanged()");
	}

}
