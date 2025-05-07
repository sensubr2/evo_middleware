package Foxtel.Dbox;

import com.nds.bmock.console.Proxy;

import ams.AbstractAmsQueue;
import ams.AmsEvent;

public class AmsQueue extends AbstractAmsQueue {
	
	public AmsQueue(Proxy proxy) {
		super(proxy);
	}
	
	public void PendPayload(String[] payload) throws InterruptedException {
		final AmsEvent evt = (AmsEvent)super.get();
		_ams.log2File("AmsQueue: PendPayload "+evt+" " +evt.getEvent()+" "+evt.getPayLoad()+/*" "+evt.getTime()+*/"\n");
		payload[0]     = evt.getPayLoad();
		return;
	}
}