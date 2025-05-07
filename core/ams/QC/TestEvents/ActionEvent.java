package TestEvents;

import ams.AbstractAmsEngine;

public class ActionEvent extends AbstractFitEvent {
	
	private String  _log;
	
	/**
	 * Constructor. If action is a delete file action, will go though the following events
	 * in the Ams queue and append all following delete file actions into one event
	 * @param action the given action
	 */
	public ActionEvent(String action, AbstractAmsEngine ams) {
		super(ams);
		if (action.matches("DeleteFile\\(\\d\\)")){
			StringBuffer del=new StringBuffer("DeleteFiles(");
			del.append(action.substring(11,action.length()-1));
			String temp;
			if (!(temp=_ams.getDeleteAction()).equals("")){
				del.append(",").append(temp).append(")");
			}
			_log=del.toString();
		}else{
			_log=action;
		}
	}
	
	@Override
	public String getOffset(String log){
		return "NA";
	}
	@Override
	public String getFitLog(String log) {
		return _log;
	}
	
	@Override
	protected String getTime(String log) {
		return "NA";
	}
	
}
