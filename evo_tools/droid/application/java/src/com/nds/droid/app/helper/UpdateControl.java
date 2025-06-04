/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name  :  PPV
 *  File Name           	:  TestCase1.java
 *  Author              	:  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.helper;

import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.app.helper.ParameterExtractor;

public class UpdateControl {

	private String URI;

	private int type;
	
	private int syntax_version;
	
	private int fileversion;
	
	private int girgit_action;
	
	private int update_mode;	
	
	private int cfg_version;

	private int project_info_syntax;
	
	private int project_type;
	
	private int project_id;
	
	private int project_ver;
	
	private int skin_id;	
	
	private int resolution_modified;
	
	private int start_date;
	
	private int end_date;	
	
	private int girgit_loc_syntax;	
	
	private int locate_mode;
	
	private int linkage_id;	
	
	private int service_id;
	
	private int transport_stream_id;
	
	private int original_network_id;
	
	private int uriLen;		

	
	public UpdateControl(TestCaseParam tcp) {		
		
		this.URI 					= ParameterExtractor.getStringParamValue(tcp, "URI");
		this.type  					= ParameterExtractor.getIntParamValue(tcp, "Type");		
		this.syntax_version  		= ParameterExtractor.getIntParamValue(tcp, "Syntax_Version");
		this.fileversion  			= ParameterExtractor.getIntParamValue(tcp, "fileversion");
		this.girgit_action			= ParameterExtractor.getIntParamValue(tcp, "girgit_action");
		this.update_mode 			= ParameterExtractor.getIntParamValue(tcp, "update_mode");	
		this.cfg_version 			= ParameterExtractor.getIntParamValue(tcp, "cfg_version");
		this.project_info_syntax    = ParameterExtractor.getIntParamValue(tcp, "project_info_syntax");
		this.project_type 			= ParameterExtractor.getIntParamValue(tcp, "project_type");
		this.project_id	  			= ParameterExtractor.getIntParamValue(tcp, "project_id");
		this.project_ver  			= ParameterExtractor.getIntParamValue(tcp, "project_version");
		this.skin_id	  			= ParameterExtractor.getIntParamValue(tcp, "skin_id");
		this.resolution_modified 	= ParameterExtractor.getIntParamValue(tcp, "resolution_modified");
		this.start_date  			= ParameterExtractor.getIntParamValue(tcp, "start_date");
		this.end_date     			= ParameterExtractor.getIntParamValue(tcp, "end_date");
		this.girgit_loc_syntax   	= ParameterExtractor.getIntParamValue(tcp, "girgit_loc_syntax");
		this.locate_mode  			= ParameterExtractor.getIntParamValue(tcp, "locate_mode");
		this.linkage_id   			= ParameterExtractor.getIntParamValue(tcp, "linkage_id");	
		this.service_id   			= ParameterExtractor.getIntParamValue(tcp, "service_id");
		this.transport_stream_id 	= ParameterExtractor.getIntParamValue(tcp, "transport_stream_id");
		this.original_network_id 	= ParameterExtractor.getIntParamValue(tcp, "original_network_id");	
		this.uriLen 				= ParameterExtractor.getIntParamValue(tcp, "uriLen");	
	}
	
	public int getGirgitAction() {return this.girgit_action;}
	public int getFileVersion() {return this.fileversion;}
	public int getUpdateMode() {return this.update_mode;}
	public int getStartDate() {return this.start_date;}
	public int getEndDate() {return this.end_date;}
	public int getLocateMode() {return this.locate_mode;}
}

