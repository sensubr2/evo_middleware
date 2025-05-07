package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.BadAMSLogException;

public class SkipBackEvent extends AbstractPlayBackEvent{

	public SkipBackEvent(AbstractAmsEngine ams) {
		super(ams);
		_eventCode=AbstractAmsEngine.OFFSET;
	}

	@Override
	public void run(String arg1) throws Exception {
		changePlayFields("000003E8","30");
		(new SpeedChangeEvent(_ams)).run("000003E8");
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		throw new UnsupportedOperationException();
	}
}
