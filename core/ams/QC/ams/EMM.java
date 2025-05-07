package ams;

public class EMM {

	private String _sampleID;
	private String _min_play_duration;
	private String _min_Speed_duration;
	private String _class_ID;
	private String _min_duration;

	public EMM(String sampleID, String min_duration, String min_play_duration, String min_Speed_duration, String class_ID) {
		_sampleID=sampleID;
		_min_play_duration= min_play_duration;
		_min_Speed_duration=min_Speed_duration;
		_class_ID=class_ID;
		_min_duration=min_duration;      
	}

	public String get_class_ID() {
		return _class_ID;
	}

	public void set_class_ID(String _class_id) {
		_class_ID = _class_id;
	}

	public String get_min_duration() {
		return _min_duration;
	}

	public void set_min_duration(String min_duration) {
		this._min_duration = min_duration;
	}

	public String get_min_play_duration() {
		return _min_play_duration;
	}

	public void set_min_play_duration(String min_play_duration) {
		this._min_play_duration = min_play_duration;
	}

	public String get_min_Speed_duration() {
		return _min_Speed_duration;
	}

	public void set_min_Speed_duration(String speed_duration) {
		_min_Speed_duration = speed_duration;
	}

	public String get_sampleID() {
		return _sampleID;
	}

	public void set_sampleID(String _sampleid) {
		_sampleID = _sampleid;
	}
}
