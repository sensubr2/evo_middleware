package Hot.UserEvents;

import TestEvents.UserEvent.AbstractUserEvent;
import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;

public class ImmediatecallbackEvent extends AbstractUserEvent {

	public ImmediatecallbackEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.IMMEDIATECALLBACK));	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		throw new UnsupportedOperationException();
	}

	@Override
	protected String getTime(String log) {
		throw new UnsupportedOperationException();
	}


}
