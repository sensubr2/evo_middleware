package BSkyB.UserEvents;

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
		if (!log.substring(10,12).equals(_ams.get_currVideoScid().subSequence(2,4)))
			throw new BadAMSLogException("Error: In PlayBack, AMS logged a Videotrack tag that is not the current Videotrack: "+ log.substring(10,12)+" instead of"+ _ams.get_currVideoScid().subSequence(2,4));
		if (!log.substring(12,14).equals(_ams.get_currAudioScid().subSequence(2,4)))
			throw new BadAMSLogException("Error: In PlayBack, AMS logged a Audiotrack tag that is not the current Audiotrack: "+ log.substring(12,14)+" instead of"+ _ams.get_currAudioScid().subSequence(2,4));
		if (!log.substring(14,16).equals(_ams.get_currDataScid().subSequence(2,4)))
			throw new BadAMSLogException("Error: In PlayBack, AMS logged a Datatrack tag that is not the current Datatrack: "+ log.substring(14,16)+" instead of"+ _ams.get_currDataScid().subSequence(2,4));	
		if (!log.substring(16,22).equals("000001"))
			throw new BadAMSLogException("Error: In PlayBack, probem with producer Id, Application Id or Video flag. does not equal 000001");
		if (!log.substring(22,30).equals(_recordedTime)){
			throw new BadAMSLogException("ERROR: In PlayBack, AMS logged a wrong recording time: |"+ log.substring(22,30)+"| instead of |"+_recordedTime+"|");
		}
		return "PlayBack(Speed="+log.substring(30,32)+")";	
	}
}
