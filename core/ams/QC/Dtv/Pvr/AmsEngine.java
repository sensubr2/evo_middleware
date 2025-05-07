package Dtv.Pvr;

import java.io.IOException;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.Converter;
import Dtv.UserEvents.PlayBackEvent;
import Dtv.TestEvents.*;
import Dtv.UserEvents.*;
import TestEvents.*;
import TestEvents.UserEvent.*;

public class AmsEngine extends AbstractAmsEngine {
	
	public static final int LIVEVIEWINGCHANGE=16;
	public static final int SURFING=17;
	public static final int AUDIOSTREAMCHANGE=33;//"21";
	public static final int VIDEOSTREAMCHANGE=34;//"22";
	public static final int DATASTEAMCHANGE=35;//"23";
	public static final int MULTIPLESTREAMCHANGE = 32;//"20";
	public static final int STANDBYINRECORD=4;//"04";
	public static final int STANDBYOUTRECORD=5;//"05";
	public static final int BOOTSCAN=8;//"08";
	public static final int BOOTEND=9;//"09";
	public static final int APPLICATIONSTART=64;//"40";
	public static final int APPLICATIONEXIT=65;//"41";
	public static final int APPLICATIONPRIVATEDATA=66;//"42";
	public static final int FILEHEADER=1;//"01";
	public static final int DATETIMERECORD=2;//"02";
	public static final int EOFRECORD=0;//"00";
	public static final int POWERUP=25;//"19";
	public static final int SIGNALFAILURE =6;// "06";
	
	public static final int PLAYBACKRECORD=80;// "50";
	public static final int PLAYEOF=81;// "51";
	public static final int RECORDINGRECORD=96;// "60";
	public static final int DIAGNOSTIC = 3;
		
	public AmsEngine() throws IOException {
		super();
		_projectName="Dtv";
		_projectType="Pvr";
		_instance=this;		
				
		STREAMTYPEAUDIO="41";
		STREAMTYPEDATA="44";
		STREAMTYPEVIDEO="56"; 
		
		NP_8103_value="032000c800010002000A";
		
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
			_eventsTable.put(STANDBYINRECORD, StandbyInEvent.class.getConstructor(arguments));
			_eventsTable.put(STANDBYOUTRECORD, StandbyOutEvent.class.getConstructor(arguments));
			_eventsTable.put(APPLICATIONSTART, StartiAppEvent.class.getConstructor(arguments));
			_eventsTable.put(APPLICATIONEXIT, ExitiAppEvent.class.getConstructor(arguments));
			_eventsTable.put(APPLICATIONPRIVATEDATA, LogiAppEvent.class.getConstructor(arguments));
			_eventsTable.put(EOFRECORD, EOFRecordEvent.class.getConstructor(arguments));
			_eventsTable.put(SIGNALFAILURE, SignalFailureEvent.class.getConstructor(arguments));	
			_eventsTable.put(PLAYBACKRECORD, PlayBackEvent.class.getConstructor(arguments));	
			_eventsTable.put(RECORDINGRECORD, RecordStopEvent.class.getConstructor(arguments));	
			_eventsTable.put(PLAYEOF, PlayEOFEvent.class.getConstructor(arguments));	
			_eventsTable.put(BOOTSCAN, APGBootScanEvent.class.getConstructor(arguments));
			_eventsTable.put(BOOTEND, APGBootEndEvent.class.getConstructor(arguments));
			_eventsTable.put(DIAGNOSTIC, DiagnosticEvent.class.getConstructor(arguments));
		}catch (Exception e) {
			e.printStackTrace();
			throw new BadAMSLogException("Error: There was a problem finding the constructor for one of the event types");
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
		return Converter.fromNumtoString(DIAGNOSTIC,2);
	}
}

