
import TestEvents.*;
import TestEvents.UserEvent.AbstractUserEvent;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import fit.ColumnFixture;

//this class runs the table "Ams Events".
public class AmsEvents extends ColumnFixture {
	public String Time;
	public String Event; 	
	public String Arg1;	
	public String Notes;	
	public String CurrAmsClass;
		
	protected AbstractAmsEngine _ams=AbstractAmsEngine.getInstance();
	private AbstractUserEvent _currEvent;
	private String _resultLog;
	private String _resultTime;
	
	public AmsEvents() throws Exception{
		super();
	}
	
	public String ExpectedResult() throws Exception{
		_currEvent=null;
		_resultLog="";
		_resultTime="";
		if (Event!=null){
			_currEvent= _ams.creatEventFromFit(this.Event);	
			_ams.advanceTime(Time);
			if (CurrAmsClass!=null)
				_ams.setCurrAmsClass(CurrAmsClass);
			_currEvent.run( Arg1);		
		}
		Time=null;
		Event=null; 	
		Arg1=null;
		Notes=null;
		String log = _ams.getLog();//get actual logs from Console
		if (log==null)
			return "";
		AbstractFitEvent curr = _ams.creatEventFromLog(log);
		try{
			_resultLog=curr.getFitLog(log);			
		} catch (BadAMSLogException e) {
			_resultLog= log+"\n"+e.getMessage() ;
		} 
		try{
			_resultTime=curr.getOffset(log);
		}catch (BadAMSLogException e) {
			_resultTime= e.getMessage();
		}
		return _resultLog;
	}

	public String TimeOffset(){
		return _resultTime;
	}
}
