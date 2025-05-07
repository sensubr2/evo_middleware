package yes.PVR;

import java.io.IOException;

import yes.UserEvents.PlayBackEvent;
import yes.TestEvents.*;
import yes.UserEvents.*;
import yes.UserEvents.SignalFailureEvent;
import TestEvents.*;
import TestEvents.UserEvent.*;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.Converter;

public class AmsEngine extends AbstractAmsEngine {
	
	public static final int EOFRECORD=0;//"02";
	public static final int FILEHEADER = 1; //"01";	
	public static final int DATETIMERECORD=2;//"02";
	public static final int POWERUP=130;//"82";
	public static final int LIVEVIEWINGCHANGE=16;//"10";
	public static final int SURFING=17;//"11";
	public static final int MULTIPLESTREAMCHANGE = 18;//"12";
	public static final int AUDIOSTREAMCHANGE=19;//"13";
	public static final int VIDEOSTREAMCHANGE=20;//"14";
	public static final int DATASTEAMCHANGE=21;//"15";
	public static final int DRVPLAYBACKRECORD=32;//"20";	
	public static final int RECORDINGRECORD=112;// "70";
	public static final int DELETERECORDING=113;//"71"
	public static final int STANDBYINRECORD=128;//"80";
	public static final int STANDBYOUTRECORD=129;//"81";
	public static final int SIGNALFAILURE =131;// "83";
	public static final int DIAGNOSTIC = 144;//"90"
	public static final int APPLICATIONSTART=160;//"A0";	
	public static final int APPLICATIONEXIT=161;//"A1";
	public static final int APPLICATIONPRIVATEDATA=176;//"B0";
	
	public AmsEngine() throws IOException {
		super();
		_instance=this;
		_projectName="yes";
		_projectType="PVR";
		
		STREAMTYPEAUDIO="41";
		STREAMTYPEDATA="44";
		STREAMTYPEVIDEO="56"; 
		
		makeEventsTable();
	}
	
	@Override
	protected Class getAmsQueueClass() {
		return AmsQueue.class;
	}
	
	@Override
	public int getReturningSCIDSize() {
		return 4;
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
			_eventsTable.put(DRVPLAYBACKRECORD, PlayBackEvent.class.getConstructor(arguments));
			_eventsTable.put(RECORDINGRECORD, RecordStopEvent.class.getConstructor(arguments));	
			_eventsTable.put(STANDBYINRECORD, StandbyInEvent.class.getConstructor(arguments));
			_eventsTable.put(STANDBYOUTRECORD, StandbyOutEvent.class.getConstructor(arguments));
			_eventsTable.put(SIGNALFAILURE, SignalFailureEvent.class.getConstructor(arguments));	
			_eventsTable.put(EOFRECORD, EOFRecordEvent.class.getConstructor(arguments));
			_eventsTable.put(APPLICATIONSTART, StartiAppEvent.class.getConstructor(arguments));
			_eventsTable.put(APPLICATIONEXIT, ExitiAppEvent.class.getConstructor(arguments));
			_eventsTable.put(APPLICATIONPRIVATEDATA, LogiAppEvent.class.getConstructor(arguments));
			_eventsTable.put(DIAGNOSTIC, DiagnosticEvent.class.getConstructor(arguments));
			//TODO - add PVR-Delete tests, events...
			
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
	public String getDiagnosticRecord() {
		return Converter.fromDecToHex(DIAGNOSTIC,2);
	}
}
