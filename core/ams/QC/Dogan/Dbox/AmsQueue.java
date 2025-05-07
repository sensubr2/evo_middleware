package Dogan.Dbox;

import com.nds.bmock.console.Proxy;

import ams.AbstractAmsQueue;
import ams.AmsEvent;

public class AmsQueue extends AbstractAmsQueue {
	
	public AmsQueue(Proxy proxy) {
		super(proxy);
	}
	
	public int PendPayload(String[] event, String[] payload, Integer[] payloadSize) throws InterruptedException {		
		final AmsEvent evt = (AmsEvent)super.get();
		_ams.log2File("AmsQueue: PendPayload "+evt+" " +evt.getEvent()+" "+evt.getPayLoad()+/*" "+evt.getTime()+*/"\n");
		event[0]       = evt.getEvent();
		payload[0]     = evt.getPayLoad();
		payloadSize[0] = payload[0].length()/2;
		return 0;
	}
}