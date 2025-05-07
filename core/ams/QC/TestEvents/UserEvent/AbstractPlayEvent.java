package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.CatalogFile;
import ams.Converter;

public abstract class AbstractPlayEvent extends AbstractUserEvent {

	protected static String _recordedTime;//the hex representation
	protected static String _RBFlag;
	protected String _eventCode;
	
	public AbstractPlayEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	protected String getTime(String log) {
		return log.substring(2,6);
	}
	
	/**
	 * @param speed
	 * @param recordedTime 
	 * @throws Exception
	 */
	protected void changePlayFields(String speed, String timeoffset) throws Exception {
		if (speed!=null){
			_speed=speed;
		}		
		
		CatalogFile file=_ams.get_currFile();
		String serviceId="";
		String time=Converter.fromDecToHex(_ams.getTime(),8);
		if (_ams.isLiveState()){ //live view state.
			_ams.setStateplay();
			serviceId=_ams.get_currServiceRef().getServise_id();
			//time=Converter.fromDecToHex(_ams.getTime(),8);
			_recordedTime=Converter.subtractHex(time , timeoffset);
			_ams.closeStreams();
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.LIVE_OFF));
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAYSTART+serviceId+_recordedTime
					+_speed+_RBFlag));
			
			
			
//			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAYOPEN+serviceId+_recordedTime
//					+_speed+_RBFlag));
//			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAY_OPEN_IMMEDIATE+serviceId+_recordedTime
//					+_speed+_RBFlag));
//			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAY_OPEN_MIN_DURATION+serviceId+_recordedTime
//					+_speed+_RBFlag));
//			
//			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.OFFSET+serviceId+_recordedTime
//					+_speed+_RBFlag));
//			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.SPEEDCHANGE+serviceId+_recordedTime
//					+_speed+_RBFlag));
			
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAYOPEN));
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAY_OPEN_IMMEDIATE));
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAY_OPEN_MIN_DURATION));
			
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.OFFSET+serviceId+_recordedTime
					+_speed+_RBFlag));
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.SPEEDCHANGE+serviceId+_recordedTime
					+_speed+_RBFlag));
									
		}else{
			if (file==null){
				serviceId=_ams.get_currServiceRef().getServise_id();
				//time=Converter.fromDecToHex(_ams.getTime(),8);
			}else{
				serviceId=file.get_serviceId();
				//time=Converter.fromDecToHex(file.get_recordTime(),8);
			}
			
			_recordedTime=Converter.subtractHex(time , timeoffset);
			_ams.SetEvent(new AmsEvent(_eventCode+serviceId+_recordedTime
					+_speed+_RBFlag));		
		}		
	}
}
