package TestEvents;

import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.Converter;


public class DateTimeRecordEvent extends AbstractFitEvent {

	public DateTimeRecordEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public String getFitLog(String log) {
		String ret="";
		if (log.length()>10){
			log=log.substring(10);
			AbstractFitEvent curr = _ams.creatEventFromLog(log);
			ret=" "+curr.getFitLog(log);
			int offset=Integer.parseInt(curr.getTime(log));// getOffset(log));
			if (offset!=0){
				throw new BadAMSLogException("ERROR: Time offset on event following this Date Time Record is not 0 :"+ offset);
			}
		}
		return "Date Time Record"+ret;
	}

	@Override
	public String getOffset(String log){
		return getTime(log);
	}
	
	protected String getTime(String log) {
		int time=Converter.fromHextoInt(log.substring(2,10));
		int file= Integer.parseInt(log.substring(log.length()-2,log.length()));
		//set startTime to be the time in which the Header arrived
		AbstractAmsEngine.getInstance().setLastHeader(time, file); 
		return Integer.toString(time);
	}
}
