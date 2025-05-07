package yes.TestEvents;

//import ams.AmsEngine;
import yes.Dbox.AmsEngine;
import TestEvents.AbstractFileHeaderEvent;
import TestEvents.DateTimeRecordEvent;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.Converter;

public class FileHeaderEvent extends AbstractFileHeaderEvent {

	public FileHeaderEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public String getFitLog(String log) {
		
		String p_u="";
		if (!log.substring(6,14).equals(Converter.fromDecToHex(_ams.getSmartCard(),8)))
			throw new BadAMSLogException("ERROR: File Header wrote a false SmartCardId "+log.substring(6,14) + "instead of "+ _ams.getSmartCard());
		if (!log.substring(24,28).equals(_ams.getSampleId()))
			throw new BadAMSLogException("ERROR: File Header wrote a false SampleId "+log.substring(24,28) + "instead of "+ _ams.getSampleId());
		if (!log.substring(28,32).equals(_ams.getEventClassId()))
			throw new BadAMSLogException("ERROR: File Header wrote a false ClassId "+log.substring(28,32) + "instead of "+ _ams.getEventClassId());
		if (!log.substring(32,34).equals(_ams.getDateTimeRecord()))
			throw new BadAMSLogException("ERROR: File Header was not followed by a date time record "+log.substring(28,32) + "instead of "+ _ams.getEventClassId());
		_time=(new DateTimeRecordEvent(_ams)).getOffset(log.substring(32,log.length()));
		if (log.charAt(42)!='$'){
			if (Converter.fromHextoInt(log.substring(42,44))!=AmsEngine.POWERUP){
				throw new BadAMSLogException("ERROR: File header was followed by an event that is not PowerUp :"+ log.substring(42,44));
			}
			if (!log.substring(44,48).equals("0000")){
				throw new BadAMSLogException("ERROR: Time offset on PowerUp event following this Date Time Record is not 0 :"+ log.substring(44,48));
			}
			p_u=" PowerUp";
		}return "File Header Date Time Record"+p_u;
	}
		
	
	@Override
	protected String getTime(String log) {
		return log.substring(16,24);
	}
}
