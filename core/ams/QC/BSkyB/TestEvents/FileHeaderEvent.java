package BSkyB.TestEvents;

import TestEvents.AbstractFileHeaderEvent;
import TestEvents.DateTimeRecordEvent;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.Converter;

public class FileHeaderEvent extends AbstractFileHeaderEvent {
	
	public FileHeaderEvent(AbstractAmsEngine ams) {
		super(ams);
	}
	
	public String getFitLog(String log) {
		if (!log.substring(16,24).equals(Converter.fromDecToHex(_ams.getSmartCard(),8)))
			throw new BadAMSLogException("ERROR: File Header wrote a false SmartCardId "+log.substring(16,24) + "instead of "+ _ams.getSmartCard());
		if (!log.substring(2,6).equals(_ams.getSampleId(4)))
			throw new BadAMSLogException("ERROR: File Header wrote a false SampleId "+log.substring(2,6) + "instead of "+ _ams.getSampleId(4));
		if (!log.substring(30,32).equals(_ams.getDateTimeRecord()))
			throw new BadAMSLogException("ERROR: File Header was not followed by a date time record ");
		_time=(new DateTimeRecordEvent(_ams)).getOffset(log.substring(30,log.length()));
		if (log.charAt(40)!='$'){
			throw new BadAMSLogException("ERROR: File Header Log is too long "+ log.substring(40,46));
		}
		return "File Header Date Time Record";
	}
		
	@Override
	protected String getTime(String log) {
		return log.substring(6,14);
	}
}
