package ams;

/**
 * @author agolbert
 * This is a struct containing  Servise_id, Transport_stream_id and Original_network_id. This 
 * is what defines a servise to AMS.
 */
public class Service_ref {
	private String _servise_id;
	private String _transport_stream_id;
	private String _original_network_id;
	
	public Service_ref(String Original_network_id, String Transport_stream_id,String Servise_id){
		_servise_id=Servise_id;
		_transport_stream_id=Transport_stream_id;
		_original_network_id=Original_network_id;
	}

	public Service_ref(Service_ref other) {
		_servise_id=other._servise_id;
		_transport_stream_id=other._transport_stream_id;
		_original_network_id=other._original_network_id;
	}

	public String getOriginal_network_id() {
		return _original_network_id;
	}

	public void setOriginal_network_id(String original_network_id) {
		this._original_network_id = original_network_id;
	}

	public String getServise_id() {
		return _servise_id;
	}

	public void setServise_id(String servise_id) {
		this._servise_id = servise_id;
	}

	public String getTransport_stream_id() {
		return _transport_stream_id;
	}

	public void setTransport_stream_id(String transport_stream_id) {
		this._transport_stream_id = transport_stream_id;
	}

	@Override
	public String toString(){
		StringBuffer ret= new StringBuffer(_original_network_id);
		ret.append(_transport_stream_id);
		ret.append(_servise_id);
		return ret.toString();
	}

	public String stringPayload() {
		StringBuffer ret= new StringBuffer(_servise_id);
		ret.append(_transport_stream_id);
		ret.append(_original_network_id);
		return ret.toString();		
	}
}
