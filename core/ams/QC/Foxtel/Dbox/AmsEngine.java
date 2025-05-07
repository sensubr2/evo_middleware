package Foxtel.Dbox;

import java.io.IOException;

import Foxtel.TestEvents.*;
import Foxtel.UserEvents.*;
import TestEvents.*;
import TestEvents.UserEvent.*;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.Converter;

public class AmsEngine extends AbstractAmsEngine {
	
	public static final int EOFRECORD=0;//"02";
	public static final int FILEHEADER = 1; //"01";	
	public static final int DATETIMERECORD=2;//"02";
	public static final int POWERUP=130;//"0x82";
	public static final int LIVEVIEWINGCHANGE=16;//"10";
	public static final int SURFING=17;//"11";
	public static final int AUDIOSTREAMCHANGE=19;//"13";
	public static final int VIDEOSTREAMCHANGE=20;//"14";
	public static final int DATASTEAMCHANGE=21;//"15";
	public static final int MULTIPLESTREAMCHANGE = 18;//"12";
	public static final int STANDBYINRECORD=128;//"80";
	public static final int STANDBYOUTRECORD=129;//"81";	
	
	public AmsEngine() throws IOException {
		super();
		_instance=this;
		_projectName="Foxtel";
		_projectType="Dbox";
						
//		INIT_SYSTEM ="1F";
//		INIT_CONFIGURATION ="20";
//		PROGRAM_OPEN  ="01";
//		STREAM_OPEN  ="03";
//		STREAM_CLOSE  ="04";
//		LIVE_TIMERTICK  ="06";
//		STANDBY_IN  ="07";
//		STANDBY_OUT ="08";
		
//		APP_START  ="14";	
//		APP_END   ="15";
//		APP_DATA   ="16";
//		SIGNAL_LOSS  ="17";
//		SIGNAL_LOCK   ="18";
//		SIGNAL_TIMERTICK  ="19";
//		CALLBACK_TIMER   ="1A";	
		
//		NP_PARAM    ="1C";
//		FS_UPDATE    ="1D";
//		IMMEDIATECALLBACK="21";
		
		STREAMTYPEVIDEO="00000001";
		STREAMTYPEAUDIO="00000002";
		STREAMTYPEDATA="00000004";	
		
		makeEventsTable();
	}
	
	@Override
	protected Class getAmsQueueClass() {
		return AmsQueue.class;
	}
	
	@Override
	public int getReturningSCIDSize() {
		return 8;
	}

	@Override
	protected void makeEventsTable() {
		Class[] arguments=new Class[]{AbstractAmsEngine.class};
		
		try {
			_eventsTable.put(EOFRECORD, EOFRecordEvent.class.getConstructor(arguments));
			_eventsTable.put(FILEHEADER, FileHeaderEvent.class.getConstructor(arguments));			
			_eventsTable.put(DATETIMERECORD, DateTimeRecordEvent.class.getConstructor(arguments));
			_eventsTable.put(LIVEVIEWINGCHANGE, TuneEvent.class.getConstructor(arguments));
			_eventsTable.put(SURFING, SurfEvent.class.getConstructor(arguments));
			_eventsTable.put(AUDIOSTREAMCHANGE, AudioChangeEvent.class.getConstructor(arguments));
			_eventsTable.put(VIDEOSTREAMCHANGE, VideoChangeEvent.class.getConstructor(arguments));
			_eventsTable.put(DATASTEAMCHANGE, DataChangeEvent.class.getConstructor(arguments));
			_eventsTable.put(MULTIPLESTREAMCHANGE, MultipleStreamChangeEvent.class.getConstructor(arguments));
			_eventsTable.put(STANDBYINRECORD, StandbyInEvent.class.getConstructor(arguments));
			_eventsTable.put(STANDBYOUTRECORD, StandbyOutEvent.class.getConstructor(arguments));
		} catch (Exception e) {
			e.printStackTrace();
			throw new BadAMSLogException("Error: There was a problem finding constructor for one of the event types");
		}
	}

	@Override
	public String FileHeader() {
		return Converter.fromNumtoString(FILEHEADER,2);
	}

	@Override
	public String getDateTimeRecord() {
		return Converter.fromNumtoString(DATETIMERECORD,2);
	}

	@Override
	public String getSampleIdCode() {
		return "8104";
	}
}
