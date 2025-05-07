package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.BadAMSLogException;

public class SpeedChangeEvent extends AbstractPlayEvent {

	public SpeedChangeEvent(AbstractAmsEngine ams) {
		super(ams);
		_RBFlag=_ams.get_RBFlag(); //i don't think we nead this
		_eventCode=AbstractAmsEngine.SPEEDCHANGE;
	}
	

	@Override
	public void run(String speed) throws Exception {
		changePlayFields(speed,"0");
	}
	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		throw new UnsupportedOperationException();
	}
}

