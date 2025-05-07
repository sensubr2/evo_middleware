package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;

public class ChangeNameParametersEvent extends AbstractUserEvent {

	public ChangeNameParametersEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String EMMName) throws Exception {
		String name="8101"; 
		if (_ams.containsEmm(EMMName)){
			_ams.setData(EMMName);			
		}
		else if(EMMName.matches("Change[\\w\\s\\,()]*")){
			String[] strings=EMMName.split("[\\s\\,()]");
			if (strings[1].matches("Sample_ID")){
				name=_ams.getSampleIdCode();
			}else if (strings[1].matches("Min_duration")){
				name=_ams.getMindurationCode();
			}
			_ams.setData(EMMName.split("[\\s\\,()]"));
		}else if (EMMName.length()==20){
			name=_ams.getSampleIdCode();
			_ams.setData(EMMName.substring(0,4),EMMName.substring(4,8),EMMName.substring(8,12),
					EMMName.substring(12,16),EMMName.substring(16,20));				
		}else{
			throw new IllegalArgumentException("ERROR: unknown NP channge format. \n Try: \" Change <param> (<new value>)\" " +
					"\n Or predefined EMM, or explicit define <Sample ID><Min_duration><Min_play_duration><Min_Speed_duration><Class_ID>");
		}
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.NP_PARAM+name+"00000000"+"0000000000"));
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		return null;
	}

	@Override
	protected String getTime(String log) {
		return null;
	}

}
