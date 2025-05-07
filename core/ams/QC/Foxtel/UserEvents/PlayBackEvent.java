package Foxtel.UserEvents;
import TestEvents.UserEvent.AbstractPlayBackEvent;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;

public class PlayBackEvent extends AbstractPlayBackEvent {
	
	public PlayBackEvent(AbstractAmsEngine ams) {
		super(ams);
	}
	
	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		if (!_ams.get_currServiceRef().getServise_id().equals(log.substring(6,14)))
			throw new BadAMSLogException("Error: In PlayBack, AMS logged a channel that is not the current channel: "+ log.substring(6,14)+" instead of"+ _ams.get_currChannel());
		if (!log.substring(14,22).equals(_recordedTime)){
			throw new BadAMSLogException("ERROR: In PlayBack, AMS logged a wrong recording time: |"+ log.substring(14,22)+"| instead of |"+_recordedTime+"|");//Converter.fromDecToHex(_ams.getRecordedTime(currChannel),8)+"| ");
		}
		if (!log.substring(30,32).equals("00")&&!log.substring(30,32).equals("01")){
			throw new BadAMSLogException("ERROR: AMS wrote an RB flag that is not 01 or 00");
		}
		return "PlayBack(RB="+log.substring(30,32).equals("01")+", Speed="+log.substring(22,30)+")";	
	}
}
