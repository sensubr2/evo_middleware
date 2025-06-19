package com.nds.core.epg.system.remoteaction;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.epg.system.remoteaction.RemoteActionUIDialogData;


public class RemoteActionUIDialogDataImpl extends RemoteActionUIDialogData{
	
    private String[] action_string;
    private int[] action_type;
    private String ui_dialog_title;
    private int dialog_type;
    
    
public RemoteActionUIDialogDataImpl(){
	ui_dialog_title = null;
	dialog_type = REMOTE_ACTION_UI_DIALOG_TYPE_NONE;
	action_type = null;
	action_string = null;
    	
    }
        
public void setUIDialogTitle(String title) {
	   
	   if(title != null){
		   this.ui_dialog_title = title;
	   }
	   else{
		   throw new IllegalArgumentException();
	   }
   }
    
  
  public void setUIDialogType(int dialogtype) {
	   
	   if(dialogtype != -1){
		   this.dialog_type = dialogtype;
	   }
	   else{
		   throw new IllegalArgumentException();
	   }
   }
   
   public void setUIAction(Hashtable actiontable) {
	   if(actiontable != null){
		   final int size = actiontable.size();
		   
		   this.action_type = new int[size];
		   this.action_string = new String[size];
		   
		   int count = 0;
		   
		   final Enumeration keyList = actiontable.keys();

		   while (keyList.hasMoreElements()) {
			   final Object obj = keyList.nextElement();
			   if (obj instanceof Integer) {
				   final Integer key = (Integer) obj;
				   final Object value = actiontable.get(key);

				   if (null == value) {
					   throw new IllegalArgumentException();
				   }
					
				   this.action_type[count] = key.intValue();
				   this.action_string[count] = (String) value;
				   count++;
					
				} else {
					throw new IllegalArgumentException();
				}
			}
	   }
	   else{
		   throw new IllegalArgumentException();
	   }
   }

}
