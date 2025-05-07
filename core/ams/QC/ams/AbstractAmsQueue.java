package ams;

import com.nds.bmock.console.EventQueue;
import com.nds.bmock.console.Proxy;

public abstract class AbstractAmsQueue extends EventQueue{
	
	private static AbstractAmsQueue instance;
	protected AbstractAmsEngine _ams=AbstractAmsEngine.getInstance();
	
	//use at your own risk. should use getInstance
	public AbstractAmsQueue() {
		super(AbstractAmsEngine.getInstance().getProxy());
		instance=this;
	}
	
	public AbstractAmsQueue(Proxy proxy){
		super(proxy);
		instance=this;
	}
	
	public static AbstractAmsQueue getInstance(){
		return instance;
	}
	
	public void InsertPayload(String buf, Integer len) throws Exception{
		_ams.log2File("insertpayload: " +buf+"\n");
	}

	public String GetNetworkId(){
		_ams.log2File("GetNetworkId: " +_ams.getNetworkId()+"\n");
		return _ams.getNetworkId();
	}
}
