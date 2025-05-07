package TestEvents;

import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.Converter;

public class EOFRecordEvent extends AbstractFitEvent {

	public EOFRecordEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public String getFitLog(String log) {
		String ret="EOF"+_ams.isEOFtoFileHeader();
		return ret;
	}

	@Override
	public String getOffset(String log){
		return Converter.fromHextoDec(getTime(log));
	}
	
	@Override
	protected String getTime(String log) {
		if (log.length()<10){
			throw new BadAMSLogException("ERROR: EOF wrote a log that is less then 5 bytes: "+log);
		}
		return log.substring(2,10);
	}
}
