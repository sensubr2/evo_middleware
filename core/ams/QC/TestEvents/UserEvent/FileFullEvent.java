package TestEvents.UserEvent;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.AbstractSsfAdapter;

public class FileFullEvent extends AbstractUserEvent {

	public FileFullEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		AbstractSsfAdapter.getInstance().set_FileSize(1200);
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
