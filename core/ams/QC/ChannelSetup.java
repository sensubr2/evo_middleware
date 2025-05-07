
import ams.AbstractAmsEngine;
import ams.ChannelPack;
import fitlibrary.SetUpFixture;

public class ChannelSetup extends SetUpFixture{
	
	AbstractAmsEngine _ams=AbstractAmsEngine.getInstance();
	
	public void channelServiceIdTransponderStreamIdOriginalNetworkIdVideoServiceIdAudioServiceIdDataServiceId(
			String channelName, String serviceId, String transponderStreamId, 
			String originalNetworkId, String videoServiceId, String audioServiceId, 
			String dataServiceId){
		ChannelPack currPack=new ChannelPack( channelName, serviceId,  transponderStreamId, 
			 originalNetworkId,  videoServiceId,  audioServiceId, 
			 dataServiceId);
		_ams.addChannelParameters(channelName,currPack);
	}	
}
