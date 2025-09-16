
//static PDB_SCRIPTS_RESULT results;
XSTATUS script220 ( void ) {

char script_name[100] = "PDB_script221";
	XSTATUS stat;
	
	
	SCRIPT_BeforeRunningScript ();

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	stat = Do_PDB_Script(220, &results);
	XAPP_Debug(XAPP_REPORT, "pdb status = %d", results.status_pdb);
	XAPP_Debug(XAPP_REPORT, "error message = %s", results.error_mess);

    pdb_status = results.script_status;
	SCRIPT_TermScript (script_name);
	//AG@NDS_VS2005: return status was added to aviod warning. should be deleted when insert a script
	return XSTATUS_OK;
}

XSTATUS script221 ( void ) {

char script_name[100] = "PDB_script221";
	XSTATUS stat;
	
	
	SCRIPT_BeforeRunningScript ();

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	stat = Do_PDB_Script(221, &results);
	XAPP_Debug(XAPP_REPORT, "pdb status = %d", results.status_pdb);
	XAPP_Debug(XAPP_REPORT, "error message = %s", results.error_mess);

    pdb_status = results.script_status;
	SCRIPT_TermScript (script_name);
	//AG@NDS_VS2005: return status was added to aviod warning. should be deleted when insert a script
	return XSTATUS_OK;
}

XSTATUS script222 ( void ) {

char script_name[100] = "PDB_script222";
	XSTATUS stat;
	
	SCRIPT_BeforeRunningScript ();

	SCRIPT_PrintScriptName (script_name, SCRIPT_START);
	XAPP_Debug(XAPP_REPORT, "<STEP name= \"Init Script\">");

	stat  = Do_PDB_Script(222, &results);

	SCRIPT_TermScript (script_name);
	//AG@NDS_VS2005: return status was added to aviod warning. should be deleted when insert a script
	return XSTATUS_OK;
}


XSTATUS script223( void ) {
	char script_name[100] = "223";
}
XSTATUS script224( void ) {
	char script_name[100] = "224";
}

XSTATUS script225( void ) {
	char script_name[100] = "225";
}
XSTATUS script226( void ) {
	char script_name[100] = "226";
}

XSTATUS script227( void ) {
	char script_name[100] = "227";
}

XSTATUS script228( void ) {
	char script_name[100] = "228";
}

XSTATUS script229( void ) {
	char script_name[100] = "229";
}

XSTATUS script230( void ) {
	char script_name[100] = "230";
}

XSTATUS script231( void ) {
	char script_name[100] = "231";
}
XSTATUS script232( void ) {
	char script_name[100] = "232";
}

XSTATUS script233( void ) {
	char script_name[100] = "233";
}
XSTATUS script234( void ) {
	char script_name[100] = "234";
}

XSTATUS script235( void ) {
	char script_name[100] = "235";
}
XSTATUS script236( void ) {
	char script_name[100] = "236";
}

XSTATUS script237( void ) {
	char script_name[100] = "237";
}

XSTATUS script238( void ) {
	char script_name[100] = "238";
}

XSTATUS script239( void ) {
	char script_name[100] = "239";
}

XSTATUS script240( void ) {
	char script_name[100] = "240";
}

XSTATUS script241( void ) {
	char script_name[100] = "241";
}
XSTATUS script242( void ) {
	char script_name[100] = "242";
}

XSTATUS script243( void ) {
	char script_name[100] = "243";
}
XSTATUS script244( void ) {
	char script_name[100] = "244";
}

XSTATUS script245( void ) {
	char script_name[100] = "245";
}
XSTATUS script246( void ) {
	char script_name[100] = "246";
}

XSTATUS script247( void ) {
	char script_name[100] = "247";
}

XSTATUS script248( void ) {
	char script_name[100] = "248";
}

XSTATUS script249( void ) {
	char script_name[100] = "249";
}

XSTATUS script250( void ) {
	char script_name[100] = "250";
}

XSTATUS script251( void ) {
	char script_name[100] = "251";
}
XSTATUS script252( void ) {
	char script_name[100] = "252";
}

XSTATUS script253( void ) {
	char script_name[100] = "253";
}
XSTATUS script254( void ) {
	char script_name[100] = "254";
}

XSTATUS script255( void ) {
	char script_name[100] = "255";
}
XSTATUS script256( void ) {
	char script_name[100] = "256";
}

XSTATUS script257( void ) {
	char script_name[100] = "257";
}

XSTATUS script258( void ) {
	char script_name[100] = "258";
}

XSTATUS script259( void ) {
	char script_name[100] = "259";
}

XSTATUS script260( void ) {
	char script_name[100] = "260";
}

XSTATUS script261( void ) {
	char script_name[100] = "261";
}
XSTATUS script262( void ) {
	char script_name[100] = "262";
}

XSTATUS script263( void ) {
	char script_name[100] = "263";
}
XSTATUS script264( void ) {
	char script_name[100] = "264";
}

XSTATUS script265( void ) {
	char script_name[100] = "265";
}
XSTATUS script266( void ) {
	char script_name[100] = "266";
}

XSTATUS script267( void ) {
	char script_name[100] = "267";
}

XSTATUS script268( void ) {
	char script_name[100] = "268";
}

XSTATUS script269( void ) {
	char script_name[100] = "269";
}

XSTATUS script270( void ) {
	char script_name[100] = "270";
}
