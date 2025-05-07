package Foxtel.TestEvents;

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
		if (!log.substring(24, 28).equals(_ams.getSampleId(4)))
			throw new BadAMSLogException(
					"ERROR: File Header wrote a false SampleId "
							+ log.substring(24, 28) + "instead of "
							+ _ams.getSampleId(4));
		if (!log.substring(6, 14).equals(
				Converter.fromDecToHex(_ams.getSmartCard(), 8)))
			throw new BadAMSLogException(
					"ERROR: File Header wrote a false SmartCardId "
							+ log.substring(6, 14) + "instead of "
							+ _ams.getSmartCard());
		if (!log.substring(32, 34).equals(_ams.getDateTimeRecord()))
			throw new BadAMSLogException(
					"ERROR: File Header was not followed by a date time record ");
		_time = (new DateTimeRecordEvent(_ams).getOffset(log.substring(32, log.length())));
		if (log.charAt(42)!='$') {
			if (log.substring(42, 48).equals("820000")) {
				return "File Header Date Time Record PowerUp";
			}
			throw new BadAMSLogException(
					"ERROR: File Header wrote an event that is not Power up "
							+ log.substring(42, 48));
		}
		return "File Header Date Time Record";
	}

	@Override
	protected String getTime(String log) {
		return log.substring(16,24);
	}
}
