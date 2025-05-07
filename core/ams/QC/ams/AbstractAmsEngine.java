package ams;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;
import java.lang.reflect.Constructor;
import java.lang.reflect.InvocationTargetException;
import java.util.Hashtable;
import java.util.LinkedList;
import java.util.Queue;

import TestEvents.AbstractFitEvent;
import TestEvents.ActionEvent;
import TestEvents.UserEvent.AbstractUserEvent;

import com.nds.bmock.console.MethodCallFilter;
import com.nds.bmock.console.Proxy;

import fitlibrary.DoFixture;

/**
 * this is the "brains" of the AMS simulator. singleton.
 * 
 * @author agolbert
 */
public abstract class AbstractAmsEngine extends DoFixture {
	protected static AbstractAmsEngine _instance;

	private FileWriter _logWriter;

	private String _time;

	private int _startTime;

	// private int _lastHeader = 0;
	private int _numOfChannel = 0;

	private NameParameter _currNameParameter;

	private Queue<String> _amsOutPut = new LinkedList<String>();

	private Hashtable<String, ChannelPack> _channelPacks;

	private Hashtable<String, EMM> _EMMList;

	private Service_ref _currServiceRef;

	private String _currVideoScid = "FFFF";

	private String _currAudioScid = "FFFF";

	private String _currDataScid = "FFFF";

	private String _currChannel;

	private CatalogFile _currFile;

	private boolean _actionFlag = false;

	private boolean _mediaBusy = false;

	private Proxy _amsProxy;

	protected String _projectName;

	protected Hashtable<Integer, Constructor> _eventsTable = new Hashtable<Integer, Constructor>();

	private Hashtable<String, CatalogFile> _catalogFiles;

	Hashtable<String, CatalogFile> _startRecordings = new Hashtable<String, CatalogFile>();

	protected String _projectType;

	private String _RBFlag;

	private boolean _liveState;

	protected String _currAms;

	protected String NP_8103_value = "032000c800010001000A";

	public static final String PROGRAM_OPEN = "01";

	public static final String PROGRAM_OFF = "02";

	public static final String STREAM_OPEN = "03";

	public static final String STREAM_CLOSE = "04";

	public static final String LIVE_TIMERTICK = "06";

	public static final String STANDBY_IN = "07";

	public static final String STANDBY_OUT = "08";

	public static final String LIVE_OFF = "0A";// "10"

	public static final String PLAYOPEN = "0B";// "11";

	public static final String PLAYSTART = "0C";// "12";

	public static final String OFFSET = "0D";// "13";

	public static final String SPEEDCHANGE = "0E";// "14";

	public static final String PLAY_OFF = "0F";// 15

	public static final String PLAY_TIMERTICK = "10";// "16";

	public static final String PLAY_EOF = "11";// "17";

	public static final String RECORDING = "12";// "18";

	public static final String BOOKING = "13";// "19";

	public static final String DELETE_PROG = "14";// "20";

	public static final String APP_START = "15";// "21";

	public static final String APP_END = "16";// "22";

	public static final String APP_DATA = "17";// "23";

	public static final String SIGNAL_LOSS = "18";// "24";

	public static final String SIGNAL_LOCK = "19";// "25";

	public static final String SIGNAL_TIMERTICK = "1A";// "26";

	public static final String APG_BOOTSCAN = "1B";// "27";

	public static final String APG_BOOTEND = "1C";// "28"

	public static final String CALLBACK_TIMER = "1D";// "29";

	public static final String NP_PARAM = "1F";// "31";

	public static final String FS_UPDATE = "20";// "32" ;

	public static final String INIT_SYSTEM = "22";// "34";

	public static final String INIT_CONFIGURATION = "23";// "35";

	public static final String IMMEDIATECALLBACK = "24";// "36";

	public static final String PLAY_OPEN_MIN_DURATION = "25";// "37";

	public static final String PLAY_OPEN_IMMEDIATE = "26";// "38";

	public static final String RB_RECORD_START = "27";// "39";
	public static final String RECORD_START = "28";// "40";
	public static final String RECORD_STOP = "29";// "41";

	public static final String CUT_AND_SAVE = "2A";// "42";
	
	public static final String PREPARE_FORWARD = "2B";// "43";

	static protected final Integer NP_8103 = 33027;

	public static String STREAMTYPEAUDIO;

	public static String STREAMTYPEDATA;

	public static String STREAMTYPEVIDEO;

	public AbstractAmsEngine() throws IOException {
		_currNameParameter = new NameParameter();
		_logWriter = new FileWriter(new File("AmsLog"));
		_time = "0000";
		_EMMList = new Hashtable<String, EMM>();
		_channelPacks = new Hashtable<String, ChannelPack>();
		_catalogFiles = new Hashtable<String, CatalogFile>();

	}

	/**
	 * 
	 */
	protected abstract void makeEventsTable();

	/**
	 * @return the singlton instance, returns null if it's not instanciated yet.
	 */
	public static AbstractAmsEngine getInstance() {
		return _instance;
	}

	/**
	 * stop this Console and nullify this instance
	 * 
	 * @throws Exception
	 */
	public void stopAmsEngine() throws Exception {
		_amsProxy.checkError();
		_amsProxy.stop();
		// instance=null;
		return;
	}

	/**
	 * Set the data to the given data using the given fields.
	 */
	public void setData(String sampleID, String minDuration,
			String minPlayDuration, String minSpeedDuration, String eventClassID) {
		_currNameParameter.setParameter(sampleID, minDuration, minPlayDuration,
				minSpeedDuration, eventClassID);
	}

	/**
	 * Set NP param using the given pre-set EMM
	 * 
	 * @param name
	 */
	public void setData(String name) {
		EMM currEMM = _EMMList.get(name);
		if (currEMM == null)
			throw new IllegalArgumentException("ERROR: " + name
					+ "isn't a known EMM");
		_currNameParameter.setParameter(currEMM.get_sampleID(), currEMM
				.get_min_duration(), currEMM.get_min_play_duration(), currEMM
				.get_min_Speed_duration(), currEMM.get_class_ID());
	}

	/**
	 * get minduration.
	 * 
	 * @param length
	 *            the length of the string to return (will chop if minduration
	 *            is longer)
	 * @return min_duration
	 */
	public String getMinDuration(int length) {
		String MinDuration = _currNameParameter.getMinDuration();
		int l = MinDuration.length();
		return MinDuration.substring(l - length, l);
	}

	/**
	 * write to log
	 * 
	 * @param msg
	 *            the given message
	 */
	public void log2File(String msg) {
		try {
			_logWriter.write(msg);
			_logWriter.flush();
		} catch (IOException e) {
			e.printStackTrace();
		}
	}

	/**
	 * add an event to the Ams Queue
	 * 
	 * @param event
	 *            the given event
	 * @throws Exception-
	 *             check for error in ams proxy
	 */
	public void SetEvent(AmsEvent event) throws Exception {
		_amsProxy.checkError();
		if (_currAms != null)
			event.addPrefix(_currAms);
		_amsProxy.put(event);

	}

	/**
	 * @return the next event in the queue
	 * @throws InterruptedException
	 */
	public AmsEvent getAmsEvent() throws InterruptedException {
		return (AmsEvent) _amsProxy.get();
	}

	/**
	 * Advance the time.
	 * 
	 * @param time
	 *            amount of time to advance
	 * @return the offset since last Date Time Record
	 * @throws Exception
	 * @throws Exception
	 *             from console
	 */
	public String advanceTime(String time) throws Exception {
		if (time == null)
			return null;
		time = Converter.addStrings(time, _time);
		_amsProxy.checkError();

		int currTime = Integer.parseInt(time);
		if (currTime < 65535)
			return (_time = time);
		_startTime += currTime;
		return (_time = "0000");
	}

	/**
	 * @return the current unix time
	 */
	public int getTime() {
		return Integer.valueOf(_time) + _startTime;
	}

	/**
	 * write to Ams output
	 * 
	 * @param data
	 *            the data to log
	 * @throws InterruptedException
	 */
	public void write(String data) {
		_amsOutPut.add(data);
	}

	/**
	 * Add a channel and it's deffinitions.
	 * 
	 * @param channelName
	 *            the name of the channel
	 * @param currPack
	 *            the channel pack to assosiate with teh given channel name
	 */
	public void addChannelParameters(String channelName, ChannelPack currPack) {
		_channelPacks.put(channelName, currPack);
		_numOfChannel++;
	}

	/**
	 * @param name
	 * @param currEMM
	 */
	public void addEMM(String name, EMM currEMM) {
		_EMMList.put(name, currEMM);
	}

	public ChannelPack getChannelPack(String channel) {
		ChannelPack curr = _channelPacks.get(channel);
		if (curr != null)
			return new ChannelPack(curr);
		throw new IllegalArgumentException("ERROR: " + channel
				+ "is not a known channel");
	}

	public String getNameParametes(Integer name) {
		if (name.equals(NP_8103))
			return NP_8103_value;
		return _currNameParameter.getNameParameters();
	}

	/**
	 * @return the next log
	 * @throws InterruptedException
	 */
	public String getLog() {
		return _amsOutPut.poll();
	}

	/**
	 * throws BadAMSLogException if serviceId is not found in known channels
	 * 
	 * @param serviceId
	 *            the given service Id
	 * @return the Channel name
	 */
	public String getChannelName(String serviceId) {
		return getChannelName(serviceId, 8);
	}

	public String getChannelName(String serviceId, int i) {
		for (ChannelPack curr : _channelPacks.values()) {
			String temp = curr.get_serviceId();
			if (temp.substring(temp.length() - i, temp.length()).matches(
					serviceId)) {
				return curr.getChannel();
			}
		}
		throw new BadAMSLogException(
				"Error: AMS logged an unknown ServiceId : " + serviceId);
	}

	/**
	 * @param newTime
	 * @throws Exception
	 */
	public void startTime(int newTime) throws Exception {
		_startTime = newTime;
		_time = "0000";

		if (_amsProxy == null)
			_amsProxy = new Proxy("AmsEngine", _projectName + _projectType
					+ "Console", new String[] {}, new MethodCallFilter(
					_projectName + "." + _projectType));
		_amsProxy.start(getAmsQueueClass());

		SetEvent(new AmsEvent(INIT_CONFIGURATION));
		SetEvent(new AmsEvent(INIT_SYSTEM));

		_amsProxy.checkError();
	}

	public int getStartTime() {
		return _startTime;
	}

	public boolean isCurrentChannel(String serviceID) {
		return isCurrentChannel(serviceID, 8);
	}

	/**
	 * check is the given serviseID maches the current suervice Id. Check the
	 * last n characters
	 * 
	 * @param serviceID
	 *            the given suervice Id
	 * @param n
	 *            the given length to compare
	 * @return true if matches
	 */
	public boolean isCurrentChannel(String serviceID, int n) {
		String str = _currServiceRef.getServise_id();
		return (str.substring(str.length() - n, str.length())
				.matches(serviceID));
	}

	public Service_ref get_currServiceRef() {
		return _currServiceRef;
	}

	public void set_currServiceRef(Service_ref serviceRef) {
		_currServiceRef = serviceRef;
	}

	public String get_currAudioScid() {
		return _currAudioScid;
	}

	public void set_currAudioScid(String audioScid) {
		_currAudioScid = audioScid;
	}

	public String get_currDataScid() {
		return _currDataScid;
	}

	public void set_currDataScid(String dataScid) {
		_currDataScid = dataScid;
	}

	public String get_currVideoScid() {
		return _currVideoScid;
	}

	public void set_currVideoScid(String videoScid) {
		_currVideoScid = videoScid;
	}

	public void setLastHeader(int time, int file) {
		AbstractSsfAdapter.getInstance().setLastHeader(time, file);
	}

	public Integer getLastHeader(int file) {
		return AbstractSsfAdapter.getInstance().getLastHeader(file);
	}

	public void addAction(String action) {
		if (_actionFlag) {
			_amsOutPut.add("act:" + action);
		}
	}

	public String get_currChannel() {
		return _currChannel;
	}

	public void set_currChannel(String channel) {
		_currChannel = channel;
		_currFile = null;
	}

	public int getSmartCard() {
		return _currNameParameter.getSmartCard();
	}

	/**
	 * get sample id in n digits
	 * 
	 * @param n
	 *            the length of the String to return
	 * @return the Sample Id
	 */
	public String getSampleId(int n) {
		String sample = _currNameParameter.getSampleID();
		int l = sample.length();
		return sample.substring(l - n, l);
	}

	public String getEventClassId() {
		return _currNameParameter.getEventClassID();
	}

	/**
	 * @throws Exception
	 */
	public void checkError() throws Exception {
		_amsProxy.checkError();
	}

	/**
	 * @throws Exception
	 */
	public void startProxy() throws Exception {
		if (_amsProxy == null)
			_amsProxy = new Proxy("AmsEngine", _projectName + _projectType
					+ "Console", new String[] {}, new MethodCallFilter(
					_projectName + "." + _projectType));
		_amsProxy.start(getAmsQueueClass());
	}

	protected abstract Class getAmsQueueClass();

	/**
	 * @throws Exception
	 */
	public void stop() throws Exception {
		_amsProxy.checkError();
		_amsProxy.stop();
		_amsProxy = null;
	}

	/**
	 * check is the given string is a known predefined EMM
	 * 
	 * @param arg1
	 *            teh given string
	 * @return true is the given string is a known predefined EMM
	 */
	public boolean containsEmm(String arg1) {
		return _EMMList.containsKey(arg1);
	}

	/**
	 * Set NP to the given data
	 * 
	 * @param strings
	 *            the given String array. strings[1] must be a known Name
	 *            Parameter, strings[2] is the value to set. string[0] is
	 *            ignored.
	 */
	public void setData(String[] strings) {
		if (strings[1].matches("Sample_ID")) {
			_currNameParameter.setSampleID(strings[2]);
		} else if (strings[1].matches("Min_duration")) {
			_currNameParameter.setMinDuration(strings[2]);
		} else if (strings[1].matches("Min_play_duration")) {
			_currNameParameter.setMinPlayDuration(strings[2]);
		} else if (strings[1].matches("Min_Speed_duration")) {
			_currNameParameter.setMinSpeedDuration(strings[2]);
		} else if (strings[1].matches("Class_ID")) {
			_currNameParameter.setEventClassID(strings[2]);
		} else {
			throw new IllegalArgumentException(
					"ERROR: the given Name Parameter is unknown");
		}
	}

	/**
	 * get all delete file actions from the queue and return them in "<filename>,<filename>,...,<filename>"
	 * format
	 * 
	 * @return
	 */
	public String getDeleteAction() {
		StringBuffer del = new StringBuffer("");
		String action;

		while (((action = _amsOutPut.peek()) != null)
				&& (action.matches("act:DeleteFile\\(\\d+\\)"))) {
			action = _amsOutPut.poll();
			del.append(action.substring(15, action.length() - 1)).append(",");

		}

		if (del.length() != 0)
			del.deleteCharAt(del.length() - 1); // remove last comma
		return del.toString();
	}

	/**
	 * @return string representing all events between EOF and FileHeader
	 */
	public String isEOFtoFileHeader() {
		if (!_actionFlag)
			return "";
		StringBuffer ret = new StringBuffer("");

		if (!_amsOutPut.peek().equals("act:Close File")) {
			return ret.toString();
		}
		ret.append(",").append(" Close File");
		_amsOutPut.poll();

		if (!"act:Open File".equals(_amsOutPut.peek())) {
			return ret.toString();
		}
		ret.append(",").append(" Open File");
		_amsOutPut.poll();

		if (_amsOutPut.peek().substring(0, 2).matches(FileHeader())) {
			ret.append(", ").append(
					creatEventFromLog(FileHeader())
							.getFitLog(_amsOutPut.poll()));
		}
		return ret.toString();
	}

	public String getNetworkId() {
		return _currServiceRef.getOriginal_network_id();
	}

	public String getTransponderId() {
		return _currServiceRef.getTransport_stream_id();
	}

	public String getChannelObjectId() {
		return _currServiceRef.getServise_id();
	}

	public String getOriginalNetworkId() {
		return _currServiceRef.getOriginal_network_id();
	}

	/**
	 * the method works the same as getSampleId(4)
	 * 
	 * @return SampleId in 4 digits
	 */
	public String getSampleId() {
		return getSampleId(4);
	}

	public String getProjectName() {
		return getName();
	}

	public Proxy getProxy() {
		return _amsProxy;
	}

	public void actionFlag(String flag) {
		log2File("ActionFlag " + flag);

		if (flag.equalsIgnoreCase("on")) {
			_actionFlag = true;
			return;
		}
		if (flag.equalsIgnoreCase("off")) {
			_actionFlag = false;
			return;
		}
		throw new IllegalArgumentException(
				"ERROR actionFlag must be either \"On\" or \"Off\"");
	}

	public abstract int getReturningSCIDSize();

	/**
	 * @return the Name for the NP param (1801 or 1800)
	 */
	public String getSampleIdCode() {
		return "8101";
	}

	public String getMindurationCode() {
		return "8101";
	}

	public abstract String FileHeader();

	public abstract String getDateTimeRecord();

	public String getName() {
		return _projectName;
	}

	public AbstractFitEvent creatEventFromLog(String amsLog)
			throws BadAMSLogException {
		String ret = "";
		int i = 0;
		if (amsLog.matches("(act:)[\\w\\s()]*")) {
			if ("act:Open File".equals(amsLog)) {
				if ("act:Close File".equals(_amsOutPut.peek())) {
					i++;
					ret = "Open File Close File X ";
					_amsOutPut.poll();
					while ("act:Open File".equals(_amsOutPut.peek())) {
						String temp = _amsOutPut.poll();
						if ("act:Close File".equals(_amsOutPut.peek())) {
							_amsOutPut.poll();
							i++;
						} else {
							ret += i + " " + temp;
						}
					}
					ret += i;
				} else {
					ret = "Open File";
				}
			} else {
				ret = amsLog.substring(4, amsLog.length());
			}

			return new ActionEvent(ret, this);
		}

		int key = Converter.fromHextoInt(amsLog.substring(0, 2));

		Constructor init = _eventsTable.get(key);

		try {
			return (AbstractFitEvent) init.newInstance(this);
		} catch (Exception e) {
			e.printStackTrace();
			throw new BadAMSLogException(
					"Error: AMS wrote a wrong format Event type |" + amsLog
							+ "| from |" + amsLog + "|");
		}
	}

	public AbstractUserEvent creatEventFromFit(String event)
			throws SecurityException, NoSuchMethodException,
			IllegalArgumentException, InstantiationException,
			IllegalAccessException, InvocationTargetException {
		event = event.replaceAll(" ", "") + "Event"; // remove spaces
		Class t;
		try {
			t = Class.forName(_projectName + ".UserEvents." + event); // first
			// look
			// in
			// this
			// project's
			// EserEvent
			// folder
		} catch (ClassNotFoundException e) {
			try {
				t = Class.forName("TestEvents.UserEvent." + event); // then try
				// in the
				// general
				// TestEvents.UserEvent
				// folder
			} catch (ClassNotFoundException e1) {
				throw new IllegalArgumentException("Error: " + event
						+ " is not a proper Event name");
			}
		}
		Class[] arguments = new Class[] { AbstractAmsEngine.class };
		Constructor init;
		init = t.getConstructor(arguments);
		return (AbstractUserEvent) init.newInstance(this);
	}

	public void addCatalogFile(String fileName, String Channel,
			String RecordTime) {
		CatalogFile file = new CatalogFile(fileName,
				_channelPacks.get(Channel), RecordTime);
		_catalogFiles.put(fileName, file);
	}

	public void closeStreams() throws Exception {
		if (_liveState) {
			if (!_currAudioScid.equals("FFFF")) {
				this.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_CLOSE
						+ AbstractAmsEngine.STREAMTYPEAUDIO));
				_currAudioScid = "FFFF";
			}
			if (!_currVideoScid.equals("FFFF")) {
				this.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_CLOSE
						+ AbstractAmsEngine.STREAMTYPEVIDEO));
				_currVideoScid = "FFFF";
			}
			if (!_currDataScid.equals("FFFF")) {
				this.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_CLOSE
						+ AbstractAmsEngine.STREAMTYPEDATA));
				_currDataScid = "FFFF";
			}
		} else if (_currFile != null) {
			ChannelPack curr = _currFile.get_channelPack();
			if (!curr.get_audioServiceId().equals("FFFF")) {
				this.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_CLOSE
						+ AbstractAmsEngine.STREAMTYPEAUDIO));
			}
			if (!curr.get_videoServiceId().equals("FFFF")) {
				this.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_CLOSE
						+ AbstractAmsEngine.STREAMTYPEVIDEO));
			}
			if (!curr.get_dataServiceId().equals("FFFF")) {
				this.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_CLOSE
						+ AbstractAmsEngine.STREAMTYPEDATA));
			}
		}
	}

	public CatalogFile getFile(String fileName) {
		return _catalogFiles.get(fileName);
	}

	public void openStreams(ChannelPack pack) throws Exception {
		String SCID;
		if (!(SCID = pack.get_videoServiceId()).matches("F+")) {
			this.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_OPEN
					+ AbstractAmsEngine.STREAMTYPEVIDEO + SCID));
		}
		this.set_currVideoScid(SCID);
		if (!(SCID = pack.get_audioServiceId()).matches("F+")) {
			this.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_OPEN
					+ AbstractAmsEngine.STREAMTYPEAUDIO + SCID));
		}
		this.set_currAudioScid(SCID);

		if (!(SCID = pack.get_dataServiceId()).matches("F+")) {
			this.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_OPEN
					+ AbstractAmsEngine.STREAMTYPEDATA + SCID));
		}
		this.set_currDataScid(SCID);
	}

	public String getRecordedTime(String currChannel) {
		return (_currFile == null ? Converter
				.fromNumtoString(this.getTime(), 8) : _currFile
				.get_recordTime());
	}

	public CatalogFile get_currFile() {
		return _currFile;
	}

	public void set_currFile(CatalogFile file) {
		_currFile = file;
	}

	public String get_RBFlag() {
		return _RBFlag;
	}

	public void set_RBFlag(String flag) {
		_RBFlag = flag;
	}

	public void setStateLive() throws Exception {
		if (!_liveState) {
			_liveState = true;
			this.SetEvent(new AmsEvent(PROGRAM_OFF));
			this.SetEvent(new AmsEvent(PLAY_OFF));
		}
	}

	public void mediaBusy(String flag) {
		log2File("MediaBusy " + flag);

		if (flag.equalsIgnoreCase("On")) {
			_mediaBusy = true;
			return;
		} else if (flag.equalsIgnoreCase("Off")) {
			_mediaBusy = false;
			return;
		} else
			throw new IllegalArgumentException(
					"ERROR mediaBusy must be either \"True\" or \"False\"");
	}

	public void setStateplay() throws Exception {
		if (_liveState) {
			_liveState = false;
			this.SetEvent(new AmsEvent(LIVE_OFF));
		}
	}

	public boolean isLiveState() {
		return _liveState;
	}

	public boolean isMediaBusy() {
		return _mediaBusy;
	}

	public String setCurrAmsClass(String currAms) {
		String ret = _currAms;
		_currAms = currAms;
		return ret;
	}

	public void switchAmsClass() {
		if (_currAms.equals("00"))
			_currAms = "01";
		else
			_currAms = "00";
	}

	public String getCurrAmsClass(Object object) {
		return _currAms;
	}

	public int getRecordingFileDuration(String arg1) {
		return _startRecordings.get(arg1).getDuration();
	}


	// time should be decimal
	public void addStartRecord(String channel, String recordTime) {
		_startRecordings.put(channel, new CatalogFile(channel, _channelPacks
				.get(channel), recordTime));
	}

	public CatalogFile getStartRecord(String arg1) {
		return _startRecordings.get(arg1);
	}

	public int getStartRecordTime(String arg1) {
		return Integer.parseInt(_startRecordings.get(arg1).get_recordTime());
	}

	public void addStartRecord(CatalogFile file) {
		_startRecordings.put(file.get_fileName(), file);
	}

	public void addCatalogFile(CatalogFile file) {
		_catalogFiles.put(file.get_fileName(), file);
	}
	
	public String getDiagnosticRecord() {return null;}
	
}
