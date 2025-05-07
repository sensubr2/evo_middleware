package BSkyB.Dual;

import java.io.IOException;

import BSkyB.TestEvents.*;
import BSkyB.UserEvents.*;
import TestEvents.*;
import TestEvents.UserEvent.*;
import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;
import ams.Converter;

public class AmsEngine extends AbstractAmsEngine {
	
	public static final int FILEHEADER = 1; //"01";	
	public static final int DATETIMERECORD=2;//"02";
	public static final int LIVEVIEWINGCHANGE=4;//"04";
	public static final int SURFING=26;//"1A";
	public static final int AUDIOSTREAMCHANGE=18;//"12";
	public static final int VIDEOSTREAMCHANGE=16;//"10";
	public static final int DATASTEAMCHANGE=20;//"14";
	public static final int MULTIPLESTREAMCHANGE = 22;//"16";
	public static final int STANDBYINRECORD=30;//"1E";
	public static final int STANDBYOUTRECORD=31;//"1F";	
	
	public static final int DRVPLAYBACKRECORD=5;//"5";
	
	public AmsEngine() throws IOException {
		super();
		_instance=this;
		_projectName="BSkyB";
		_projectType="Dual";
		_currAms="00";
		
		STREAMTYPEVIDEO="56";
		STREAMTYPEAUDIO="41";
		STREAMTYPEDATA="44";	
		
		makeEventsTable();
	}
	
	@Override
	protected Class getAmsQueueClass() {
		return AmsQueue.class;
	}
	
	@Override
	public int getReturningSCIDSize() {
		return 2;
	}
	
	@Override
	public String getSampleIdCode() {
		return "8100";
	}
	
	@Override
	public String getMindurationCode() {
		return "8101";
	}

	@Override
	protected void makeEventsTable() {
		Class[] arguments=new Class[]{AbstractAmsEngine.class};
		
		try {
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
			_eventsTable.put(DRVPLAYBACKRECORD, PlayBackEvent.class.getConstructor(arguments));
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
	
	public void startTime(int newTime) throws Exception{
		super.startTime(newTime);
		setCurrAmsClass("01");
		SetEvent(new AmsEvent(INIT_CONFIGURATION));
		SetEvent(new AmsEvent(INIT_SYSTEM));
	}
}
