package TestEvents.UserEvent;

import TestEvents.AbstractFitEvent;
import ams.*;

public abstract class AbstractUserEvent extends AbstractFitEvent {
	
	protected String _speed;

	public AbstractUserEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	abstract public void run(String arg1) throws Exception;
}
