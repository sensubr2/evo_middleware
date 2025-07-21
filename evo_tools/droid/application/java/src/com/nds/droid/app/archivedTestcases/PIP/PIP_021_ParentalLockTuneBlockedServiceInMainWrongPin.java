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
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * @author chandrababuk
 *
 */
public class PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin  extends TestCase implements StreamStateListener {

	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private VideoGuardManager videoGuardManager = null;
	private DVBService service = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	private CAStatusListenerImpl caListener = new CAStatusListenerImpl();
	
	byte[] password = new byte[4];
	
	private boolean isFirstTimeMainTuned = false;
	private boolean isCAPasswordEntered = false;
	private boolean isMainTuned = false;
	private boolean isPIPTuned = false;
	private boolean isBlocked = false;
	
	boolean passwordVerify = false;
	boolean overrideRestriction = false;
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][init()] Inside init()");
		
		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][init()] Get VideoGuardManager");
		videoGuardManager = VideoGuardManager.getInstance();
		
		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		
		
		try {
			
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][init()] Tune in Main");
			service = (DVBService) PIPSuite.getService(0);
			streamManager.tune(service.getServiceLocator());
						
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][init()] Tune to service failed. InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][init()] Tune to service failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][init()] Register Listener failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		
		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] Inside execute()");
		
		try {
			
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] De Register CAStatusListener");
			VideoGuardManager.getInstance().deRegisterCAStatusListener(caListener);
			
			if(isMainTuned){
				TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			if(isBlocked){
				TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] Remove all Blocked Services");
				PIPSuite.removeBlockedServices();
			}
			
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] Get PIP PlayerContext");
			playerContext = playerContextManager.getContext(pipContextId);
						
			if(playerContextManager != null && playerContext != null){
				
				TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] Remove Listener from Player Context");
				playerContext.removeListener(listener);
				
				if(isPIPTuned){
					TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
								
			}
				
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] Remove Listener failed. IllegalArgumetException : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		}	
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][unInit()] Inside unInit()");
		
		
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		listener = null;
		videoGuardManager = null;
		service = null;
		password = null;
		
		  
		
		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][unInit()] Exit from unInit()");
	}
	
	
	class PlayerContextStatusListenerImpl implements PlayerContextStatusListener {

		public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
			StreamStateEvent streamStateEvent = null;
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
			
			switch (playerContextEvent.getType()){
				
				case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
				
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStaeEvent");
					streamStateEvent = (StreamStateEvent) playerContextEvent;
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
					
					if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
						
						if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
							isPIPTuned = true;
							
							try {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Register CAStatusListener with VideoGuardManager");
								videoGuardManager.registerCAStatusListener(caListener);
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Blocking Service ");
								isBlocked = PIPSuite.blockService(service);
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Is Blocked Status : "+isBlocked);
								
								if(isBlocked){
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Tune to BlockedService in Main");
									streamManager.tune(service.getServiceLocator(),true);
								}
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Wait for tune to blocked service");
								stall(PIPSuite.BLOCKED_CHANNEL_TUNE_STALL_TIME);
								
							} catch (InvalidLocatorException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
							} catch (StreamException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] StreamException : "+e.getMessageId()+" : "+e.getMessage());
							} catch (InvalidParameterException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
							}
							
						} else if (streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED){
							isPIPTuned = false;
						}
						
					}
									
					break;
				
				default:
					break;
			
			} 
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Is PIP Tuned Status : "+isPIPTuned);
						
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
		}
		
		
	}
	
	class CAStatusListenerImpl implements CAStatusListener{

		public void caStatusChange(CAStatus caStatus, int purchaseStatus,
				EventLocator eventLocator, int notificationType) {

			TestLog
					.info("[CAStatusListenerImpl][caStatusChange()] Inside caStatusChange()");
			
			TestLog.info("[CAStatusListenerImpl][caStatusChange()] Got caStatusChange Callback" + notificationType);

			TestLog.info("[CAStatusListenerImpl][caStatusChange()] Current Channel Number : "+ service.getServiceChannelNumber());

			TestLog
					.info("[CAStatusListenerImpl][caStatusChange()] Get CAMessage");
			CAMessage caMsg = caStatus.getCAMessage();

			TestLog.info("[CAStatusListenerImpl][caStatusChange()] CA Message Number : " + caMsg.getNumber());

			switch (caMsg.getNumber()) {
			case CAMessage.CHANNEL_BLOCKED:
				
				if(!isCAPasswordEntered){
					isCAPasswordEntered = true;
					TestLog.info("[CAStatusListenerImpl][caStatusChange()] Got CA Status as Channel Blocked");
					//setResult(PASS);
					try {
						password = PIPSuite.WRONG_PASSWORD;

						passwordVerify = videoGuardManager.verifyPassword(password);

						TestLog.info("[CAStatusListenerImpl][caStatusChange()] PasswordVerify = " + passwordVerify);

						if (!passwordVerify) {
							setResult(PASS);
						} else {
							TestLog.info("[CAStatusListenerImpl][caStatusChange()] Invalid Password : Testcase failed");
							setResult(FAIL);
						}

					} catch (Exception e) {

						TestLog.info("[CAStatusListenerImpl][caStatusChange()] ERR: General Exception: "+ e.getMessage());
						setResult(FAIL);
					}
					
				}
				
				
				break;
				
			case CAMessage.CLEAR:
				TestLog.info("[CAStatusListenerImpl][caStatusChange()] Got CA Status as Clear ");
				
				/*if (overrideRestriction) {
					TestLog.info("[CAStatusListenerImpl][caStatusChange()] CAMessage as CLEAR");
					setResult(PASS);
				} else {
					setResult(FAIL);
				}*/
				break;
				
			default:
				break;
			}
			
			TestLog
					.info("[CAStatusListenerImpl][caStatusChange()] Exit from caStatusChange()");
		
			
		}
		
	}
	
	public void streamStateChanged(int streamType, int newState) {

		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Inside streamStateChanged()");
	    
		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		
		if(streamType == StreamType.LIVE){
			
			if(newState == StreamStateEvent.STREAM_STATE_STARTED){

				if(!isFirstTimeMainTuned){
					
					isMainTuned = true;
					//isTuned = true;
					TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					
					//create MainWindow Context
					try {
						TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Get playerContexts");
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Get Player Context Failed");
						}
					}
					
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
						
						playerContext = playerContexts[index];
						
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Add Listener with PIP PlayerContext");
							playerContext.addListener(listener);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] PIP ContextId : "+pipContextId);
							break;
						} else {
							//mainContextId = playerContext.getContextID();
							TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] No PIP PlayerContext");
						}
					}

					try {
						TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite.getServiceLocator(1));
						
						TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Waiting for tune in PIP");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
							TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Select ServiceLocator Operation failed");
						}
					}
					
					isFirstTimeMainTuned = true;
					
				}
				
				
				
			
			} else if (newState == StreamStateEvent.STREAM_STATE_STOPPED){
				isMainTuned = false;
			}
			
		}
			
		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Is Main Tuned Status : "+isMainTuned);	
		TestLog.info("[PIP_021_ParentalLockTuneBlockedServiceInMainWrongPin][streamStateChanged()] Exit from streamStateChanged()");
		
	
		
	}

}