package Dtv.UserEvents;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;
import TestEvents.UserEvent.AbstractSignalFailureEvent;


public class SignalFailureEvent extends AbstractSignalFailureEvent {

	public SignalFailureEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public String getFitLog(String log){
	if (!log.substring(14,22).equals(_ams.getChannelObjectId())){
		throw new BadAMSLogException("ERROR: signal failure sent a channel Id that is not the current channel, |"+
				log.substring(14,22)+"| instead of |"+(_ams.getChannelObjectId())+"|");
	}
	if (!log.substring(22,24).equals(_ams.getTransponderId())){
		throw new BadAMSLogException("ERROR: signal failure sent a Transponder Id that is not the current Transponder ID |"+
				log.substring(22,24)+"| instead of |"+(_ams.getTransponderId())+"|");
	}
	return "Signal Failure";
	}

	@Override
	public void run(String arg1) throws Exception {
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.SIGNAL_LOSS+"00000000"
				+_ams.get_currServiceRef().getServise_id()+_ams.get_currServiceRef().getTransport_stream_id()));
	}
}
