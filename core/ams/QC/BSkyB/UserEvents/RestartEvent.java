package BSkyB.UserEvents;

import ams.AbstractAmsEngine;
import ams.AmsEvent;

public class RestartEvent extends TestEvents.UserEvent.RestartEvent {

	public RestartEvent(AbstractAmsEngine ams) {
		super(ams);
	}
	
	public void run(String arg1) throws Exception{
		super.run(arg1);
		_ams.switchAmsClass();
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.INIT_CONFIGURATION));
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.INIT_SYSTEM));
		_ams.switchAmsClass();
		
	}

}
