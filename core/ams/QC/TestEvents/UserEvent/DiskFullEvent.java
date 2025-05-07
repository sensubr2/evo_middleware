package TestEvents.UserEvent;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.AbstractSsfAdapter;

public class DiskFullEvent extends AbstractUserEvent {

	public DiskFullEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		AbstractSsfAdapter _ssf=AbstractSsfAdapter.getInstance();
		_ssf.set_freeSpace(100);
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
