package TestEvents;

//import ams.AmsEngine;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.Converter;

public abstract class AbstractFileHeaderEvent extends AbstractFitEvent {

	public AbstractFileHeaderEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	//protected AmsEngine _ams=AmsEngine.getInstance();
	protected String _time;
	
	@Override
	public String getOffset(String log){
		if (!getTime(log).equals(Converter.fromDecToHex(_ams.getTime(),8)))
			throw new BadAMSLogException("ERROR: file header loged a time that is not the current time: "+getTime(log)+" instead of "+Converter.fromDecToHex(_ams.getTime(),8));
		return _time;
	}
}
