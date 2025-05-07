package ams;


public abstract class AbstractAmsTimer {
	protected AbstractAmsEngine _ams=AbstractAmsEngine.getInstance();
	private AbstractAmsTimer instance;
	private int _tag=1;
	
	public AbstractAmsTimer(){
		instance =this;
	}
	
	public AbstractAmsTimer getInstance(){
		return instance;
	}
	
	public void Init(Integer t,Integer tag){
		_ams.log2File("Init Timer( "+ t+"," +tag +") \n"  );
	}
	
	//creat event and return timer handle
	public int Start(Integer sec, Integer tag) throws Exception{
		_ams.log2File("start timer: sec="+sec+"old tag= "+tag.toString()+ " new tag="+_tag +"\n");//"0011\n");
		return _tag++;
	}
	
	public Long GetCurrTime(){
		_ams.log2File("AMSTimer: GetCurrTime "+_ams.getTime()+" \n");
		return new Long(_ams.getTime());//,_ams.getStartTime());
	}
	
	public int Stop(Integer tag){
		_ams.log2File("AMSTimer: Stop tag="+tag+" \n");
		return 0;
	}
}
