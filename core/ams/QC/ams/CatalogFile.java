package ams;

public class CatalogFile {

	private String _fileName;
	private ChannelPack _channelPack;
	private String _recordTime; //the time of the first "packet"
	private int _duration=0;
	private String _endTime;
	private String _startTime;//the start time for the last record (different from _recordTime if there are more then one recording on this file
	
	public CatalogFile(String fileName, ChannelPack pack, String recordTime) {
		_fileName=fileName;
		_channelPack= pack;
		_recordTime=recordTime;
		_startTime=recordTime;
	}
//	public CatalogFile(String fileName, ChannelPack pack, String recordTime, int duration) {
//		_fileName=fileName;
//		_channelPack= pack;
//		_recordTime=recordTime;
//		_duration = duration;
//	}
	public String get_fileName() {
		return _fileName;
	}
	public void set_fileName(String name) {
		_fileName = name;
	}
	public String get_recordTime() {
		return _recordTime;
	}
	public void set_recordTime(String time) {
		_recordTime = time;
	}
	public ChannelPack get_channelPack() {
		return _channelPack;
	}
	public void set_channelPack(ChannelPack pack) {
		_channelPack = pack;
	}
	public String get_serviceId() {
		return _channelPack.get_serviceId();
	}
	public int getDuration() {
		return _duration;
	}
	public void setDuration(int duration) {
		_duration=duration;
	}
	public void setEndTime(String endTime) {
		_endTime=endTime;
	}
	public String getEndTime() {
		return _endTime;
	}
	public String getStartTime() {
		return _startTime;
	}
	public void setStartTime(String start) {
		_startTime=start;
	}
}
