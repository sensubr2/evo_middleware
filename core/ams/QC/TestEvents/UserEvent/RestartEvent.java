package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;

public class RestartEvent extends AbstractUserEvent{

	public RestartEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		_ams.stop();
		_ams.startProxy();
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.INIT_CONFIGURATION));
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.INIT_SYSTEM));
		_ams.log2File("Restart\n");
		_ams.creatEventFromFit("Tune").run(_ams.get_currChannel());
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		throw new UnsupportedOperationException();
	}

	@Override
	protected String getTime(String log) {
		throw new UnsupportedOperationException();
	}

}
