package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;

public class Min_durationExpiredEvent extends AbstractUserEvent {


	public Min_durationExpiredEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String timerType) throws Exception {
		String prefix="";
		if (timerType.matches("Tune"))
			prefix=AbstractAmsEngine.LIVE_TIMERTICK;
		else if (timerType.matches("Signal Failure"))
			prefix=AbstractAmsEngine.SIGNAL_TIMERTICK;
		else if (timerType.matches("Connection Window"))
			prefix=AbstractAmsEngine.CALLBACK_TIMER;
		else if (timerType.matches("(PlayBack)|(Speed)"))
			prefix=AbstractAmsEngine.PLAY_TIMERTICK ;
		else if (timerType.matches("Forward Callback"))
			prefix=AbstractAmsEngine.PREPARE_FORWARD;
		else	
			throw new IllegalArgumentException("ERROR: "+ timerType+" is not a leagal type of timer");
		
		_ams.SetEvent(new AmsEvent("4026531840",prefix+"00000000"));
	}

	@Override
	public String getFitLog(String log) {
		throw new UnsupportedOperationException("Error: Class MinDurationExpired cannot handle logs");
	}

	@Override
	public String getTime(String log) {
		throw new UnsupportedOperationException("Error: Class MinDurationExpired cannot handle logs");
	}
}
