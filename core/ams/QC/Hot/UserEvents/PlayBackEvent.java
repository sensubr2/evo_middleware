package Hot.UserEvents;
import TestEvents.UserEvent.AbstractPlayBackEvent;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;

public class PlayBackEvent extends AbstractPlayBackEvent {

	public PlayBackEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		if (!_ams.get_currServiceRef().getServise_id().substring(4,8).equals(log.substring(6,10)))
			throw new BadAMSLogException("Error: In PlayBack, AMS logged a channel that is not the current channel: "+ log.substring(6,10)+" instead of"+ _ams.get_currChannel());
		if (!log.substring(10,18).equals(_recordedTime)){
			throw new BadAMSLogException("ERROR: In PlayBack, AMS logged a wrong recording time: |"+ log.substring(10,18)+"| instead of |"+_recordedTime+"|");
		}
		if (!log.substring(26,28).equals("00")&&!log.substring(26,28).equals("01")){
			throw new BadAMSLogException("ERROR: AMS wrote an RB flag that is not 01 or 00");
		}
		return "PlayBack(RB="+log.substring(26,28).equals("01")+", Speed="+log.substring(18,26)+")";	
	}
}
