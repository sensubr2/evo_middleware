package ams;

public class AbstractVerifierAdapter {
	protected AbstractAmsEngine _ams=  AbstractAmsEngine.getInstance();
	private static AbstractVerifierAdapter instance;
	
	public AbstractVerifierAdapter(){
		instance=this;
	}

	public static AbstractVerifierAdapter getInstance(){
		return instance;
	}

	public int GetCardId(){
		_ams.log2File("SsfAdapter getCardId: "+_ams.getSmartCard()+"\n");
		return _ams.getSmartCard();
	}
}
