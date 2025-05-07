package ams;

public class ChannelPack {

	private String _channel; 
	private Service_ref _serviceRef;
	private String _videoServiceId;
	private String _audioServiceId; 
	private String _dataServiceId;
	 
	
	/**
	 * @param channel the channel "name" for the user (1, 12, ...any string)
	 * @param serviceId the serviceId in 8 digit.
	 * @param transponderStreamId  -in 2 digit.
	 * @param originalNetworkId -in 4 digit
	 * @param videoServiceId -in 4 digit
	 * @param audioServiceId -in 4 digit
	 * @param dataServiceId -in 4 digit
	 */
	public ChannelPack(String channel, String serviceId, String transponderStreamId, 
			String originalNetworkId, String videoServiceId, String audioServiceId, String dataServiceId){
//		if ( (!serviceId.matches("[\\dA-F]*"))||
//				(!transponderStreamId.matches("[\\dA-F]*"))||(!originalNetworkId.matches("[\\dA-F]*"))||
//						(!videoServiceId.matches("[\\dA-F]*"))||(!audioServiceId.matches("[\\dA-F]*"))||
//						(!dataServiceId.matches("[\\dA-F]*"))){
//			throw new IllegalArgumentException("Error: All Channel Data inputs must enclude only Hex format (0..9,A..F)");
//		}
//		if (( serviceId.length()!=8)||( transponderStreamId.length()!=2)||( originalNetworkId.length()!=4)||
//				( videoServiceId.length()!=4)||( audioServiceId.length()!=4)||( dataServiceId.length()!=4)){
//			throw new IllegalArgumentException("Error: the inputs length must be 4 except " +
//			"transponderStreamId which must be 2");
//		}
		_channel=channel; 
		_serviceRef=new Service_ref(originalNetworkId, transponderStreamId, serviceId);
		_videoServiceId=videoServiceId;
		_audioServiceId=audioServiceId; 
		_dataServiceId=dataServiceId;
	}

	public ChannelPack(ChannelPack other) {
		_channel=other._channel; 
		_serviceRef=new Service_ref(other._serviceRef);
		_videoServiceId=other._videoServiceId;
		_audioServiceId=other._audioServiceId; 
		_dataServiceId=other._dataServiceId;
	}

	public String get_videoServiceId() {
		return _videoServiceId;
	}


	public void set_videoServiceId(String videoServiceId) {
		checkLeagal(videoServiceId,4, "videoServiceId");
		
		_videoServiceId = videoServiceId;
	}
	
	public String get_audioServiceId() {
		return _audioServiceId;
	}


	public void set_audioServiceId(String audioServiceId) {
		checkLeagal(audioServiceId,4, "audioServiceId");							
		_audioServiceId = audioServiceId;
	}

	public String get_dataServiceId() {
		return _dataServiceId;
	}


	public void set_dataServiceId(String dataServiceId) {
		checkLeagal(dataServiceId,4, "dataServiceId");					
		_dataServiceId = dataServiceId;
	}


	public String get_originalNetworkId() {
		return _serviceRef.getOriginal_network_id();
	}


	public void set_originalNetworkId(String networkId) {
		checkLeagal(networkId,4, "OriginalNetworkId");
		_serviceRef.setOriginal_network_id(networkId);
	}

	/**
	 * @param networkId
	 */
	private void checkLeagal(String networkId, int length, String name) {
//		if (( networkId.length()!=length)){
//			throw new IllegalArgumentException("Error: "+name+"length must be"+length);
//		}
//		if (!(networkId.matches("[\\dA-F]*"))){
//			throw new IllegalArgumentException("Error: All Channel Data inputs must enclude only Hex format (0..9A..F)");
//		}
	}


	public String get_serviceId() {
		return _serviceRef.getServise_id();
	}


	public void set_serviceId(String serviceId) {
		checkLeagal(serviceId,8, "serviceId");
		_serviceRef.setServise_id(serviceId);
	}


	public String get_transponderStreamId() {
		return _serviceRef.getTransport_stream_id();
	}


	public void set_transponderStreamId(String transponderStreamId) {
		checkLeagal(transponderStreamId,2, "transponderStreamId");
		_serviceRef.setTransport_stream_id(transponderStreamId);
	}


	public String getChannel() {
		return _channel;
	}
	
	public Service_ref get_serviceRef() {
		return _serviceRef;
	}


	public void set_serviseRef(Service_ref ref) {
		_serviceRef = ref;
	}


	public String get_channel() {
		return _channel;
	}


	public void set_channel(String channel) {
		this._channel = channel;
	}

	public String get_programId() {
		return Converter.fromDecToHex(_serviceRef.getServise_id(),8);
	}
}
