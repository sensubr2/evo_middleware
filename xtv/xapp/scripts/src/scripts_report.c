/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
   
   - functions for the xml report generation.
	 They are defined in scripts_xapp.h, and called by scripts_xapp.c.



  ===========================================================================
   File name: scripts_report.c    Author:   Date: 03/06/07

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "scripts_xapp.h"
#include "xapp.h"
#include "xapp_scriptgen.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>


/*****************************************************************************\
  \Variables
\*****************************************************************************/
FILE *xml_file;
XBOOL xml_file_exist=XFALSE;
XBOOL in_test_set=XFALSE;
char xml_file_name [100] ;
char file_name[50];
FILE *html_file;
char html_file_name [100] ;


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */



/*****************************************************************************\
  \Functions implementations
\*****************************************************************************/


/*===========================================================================*/
/* report functions section */


/*===========================================================================*/
XSTATUS REPORT_PrintCurrentTime(int script_state) 
/*!<
  \Description: Print the current local stb time to the xml file
  \Parameters: 			   
	  \- script_state
  \Returns:      
	  - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*===========================================================================*/
{
	struct tm t;
	MWARE_TIME current_time;
	XSTATUS status=XSTATUS_OK;
	char local_time[20]; 

	status = XAPP_SCHED_GetCurrentTime (&current_time);
	status |= XAPP_SCHED_ConvertMwTimeToAnsiTimeLocal (&current_time, &t);
	strftime(local_time, 20, "%x %X", &t);//display "mm/dd/yy hh:mm:ss"

	switch (script_state) {
		case SCRIPT_START:
			fprintf(xml_file,"\n<START_TIME>%s</START_TIME>",local_time );		
			break;
		case SCRIPT_END:
			fprintf(xml_file,"\n<END_TIME>%s</END_TIME>", local_time);
			break;
		default:
			break;
	}

	return status;
}


/*===========================================================================*/
XSTATUS REPORT_InitReport()
/*!<
  \Description: Create and open xml report file , write initial text to file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 
{	 
	struct tm t;
	time_t ltime;
	char time_format [20];
	HKEY hKey; 
	DWORD exists; 
	char key_name [20];
	FILE *fp;


	if (xml_file_exist)
	{
		return XSTATUS_ERROR;
	}
	
	time( &ltime); 
    localtime_s (&t, &ltime);
	strftime(time_format, 20, "%y%m%d_%H%M%S", &t);

	sprintf_s (file_name, sizeof (file_name) ,"%s_%s",stb_name, time_format);
	sprintf_s (xml_file_name,sizeof (xml_file_name), "%s\\%s.xml", log_folder, file_name);
   
#ifdef SCRIPTS_MOR	
	if ( ( fopen_s (&fp, "xmlname.txt", "w") ) != 0 )
		{
		XAPP_Debug (X_ERROR,"xmlname.txt!!!!!!");
		return XSTATUS_ERROR ;
		}

	fprintf_s(fp,"%s",xml_file_name); 
	fclose(fp);
 #endif 
	if (( fopen_s (&xml_file, xml_file_name, "a+")) != 0)
	{	
		xml_file_exist=XFALSE;
		XAPP_Debug (XSTATUS_ERROR, "Can not open xml report file" );
		return XSTATUS_ERROR;
	}
	xml_file_exist=XTRUE;
		
	fprintf(xml_file,"<?xml version=\"1.0\" encoding=\"windows-1252\"?>\n");
        fprintf(xml_file,"<?xml-stylesheet type=\"text/xsl\" href=\"xsl_file.xsl\" ?>");
	fprintf(xml_file,"\n<Report>" );
	
	//print file name to xml file for database query
	fprintf(xml_file, "\n<File_Name>%s.xml</File_Name>",file_name); 
	
	//print versions and date to xml file for database query
	fprintf(xml_file, "\n<Project>%s</Project>",image_project);
	fprintf(xml_file, "\n<Platform>%s</Platform>",image_platform);
	fprintf(xml_file, "\n<TreeVersion>%s</TreeVersion>",tree_version);
	fprintf(xml_file, "\n<XtvVersion>%s</XtvVersion>",xtv_version);
	fprintf(xml_file, "\n<XappVersion>%s</XappVersion>",XAPP_SCRIPTGEN_VERSION);
	fprintf(xml_file, "\n<StbName>%s</StbName>",stb_name);
	fprintf(xml_file, "\n<TestRun_Date>%s</TestRun_Date>",xapp_run_date);
	
	in_test_set=XFALSE;
	fclose(xml_file);
	       
	//AG@NDS: xsl file was changed and there is no need to generate HTML
	//REPORT_GenerateHtml ();
	       
	//Update the report name (xml_file_name) in the registry
	if(RegCreateKeyEx(HKEY_LOCAL_MACHINE,TEXT("Software\\NDS\\XAPP"),NULL,NULL,REG_OPTION_NON_VOLATILE,KEY_ALL_ACCESS,NULL,&hKey,&exists)==ERROR_SUCCESS)
	{
		sprintf_s (key_name, sizeof (key_name), "Report_%s", stb_name);
		if(RegSetValueEx(hKey,TEXT(key_name),NULL,REG_SZ,xml_file_name,strlen (xml_file_name)+1)!=ERROR_SUCCESS)
		{
			XAPP_Debug (XSTATUS_OK,"Failed to write a value of %s to the key %s.", xml_file_name, key_name);
		}
		RegCloseKey(hKey);
	}
	else
	{
		XAPP_Debug (XSTATUS_ERROR, "xapp registry was NOT created under local machine");
	}
	     
	return XSTATUS_OK;

}
/*===========================================================================*/
XSTATUS  REPORT_InitTestSet(char*test_set_name)
/*!<
  \Description: Write initial text of Test Set to file
  \Parameters: 			   
	  \- test_set_name
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 
{
	if (!xml_file_exist)
	{
		return XSTATUS_ERROR;
	}

	if (( fopen_s (&xml_file, xml_file_name, "a+")) != 0)
	{	
		xml_file_exist=XFALSE;
		XAPP_Debug (XSTATUS_ERROR, "Can not open xml report file" );
		return XSTATUS_ERROR;
	}

	fprintf(xml_file,"\n<TestSet>" );
	if (strcmp(test_set_name, "None"))//there is test_set_name
	{
		fprintf(xml_file,"\n<TestSet_Name>%s</TestSet_Name>", test_set_name );
	}
	else if (strcmp(curr_running_set, "No_Script_Set"))//there is test_set_name
	{
		fprintf(xml_file,"\n<TestSet_Name>%s</TestSet_Name>", curr_running_set );
	}
	in_test_set=XTRUE;

	fclose (xml_file);

	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS  REPORT_InitScript()
/*!<
  \Description: Write initial text of Script to file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 
{	
	if (!xml_file_exist)
	{
		return XSTATUS_ERROR;
	}

		//generate TestSet tags in case a single script is running
	if (!in_test_set)
	{
		REPORT_InitTestSet ("None");
	}

	if ((fopen_s(&xml_file, xml_file_name, "a+")) != 0)
	{	
		xml_file_exist=XFALSE;
		XAPP_Debug (XSTATUS_ERROR, "Can not open xml report file" );
		return XSTATUS_ERROR;
	}

	fprintf(xml_file,"\n<Script>" );
	REPORT_PrintCurrentTime(SCRIPT_START);

	fflush (xml_file);

	return XSTATUS_OK;
}

/*============================================================================*/
XSTATUS REPORT_TermReport()
/*!<
  \Description: Terminate the report: close file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 
{	
	HKEY hKey; 
	char key_name [20];
	
	if (!xml_file_exist)
	{
		return XSTATUS_ERROR;
	}

	//generate TestSet tags in case a single script is running
	if (in_test_set)
	{
		REPORT_TermTestSet ();
	}

	if (( fopen_s(&xml_file, xml_file_name, "a+")) !=0)
	{	
		xml_file_exist=XFALSE;
		XAPP_Debug (XSTATUS_ERROR, "Can not open xml report file" );
		return XSTATUS_ERROR;
	}

    fprintf(xml_file,"\n</Report>");
	fclose(xml_file);
	xml_file_exist=XFALSE;

	//Delete the report name from the registry
	if(RegOpenKeyEx(HKEY_LOCAL_MACHINE,TEXT("Software\\NDS\\XAPP"),NULL,KEY_ALL_ACCESS,&hKey)==ERROR_SUCCESS)
	{
		sprintf_s (key_name, sizeof (key_name),"Report_%s", stb_name);
		if (RegDeleteValue (hKey, TEXT(key_name))!=ERROR_SUCCESS)
		{
			XAPP_Debug (XSTATUS_OK,"Failed to delete the key %s.",key_name );
		}
		RegCloseKey(hKey);
	}
	else
	{
		XAPP_Debug (XSTATUS_OK, "Failed to open xapp registry");
	}

	SCRIPT_NotifyXProcess ("ALL"); 

	return XSTATUS_OK;
	
}
/*============================================================================*/
XSTATUS REPORT_TermTestSet()
/*!<
  \Description: Write ending text of test set to file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 
{	 
	if (!xml_file_exist)
	{
		return XSTATUS_ERROR;
	}

	if ((fopen_s(&xml_file, xml_file_name, "a+")) != 0)
	{	
		xml_file_exist=XFALSE;
		XAPP_Debug (XSTATUS_ERROR, "Can not open xml report file" );
		return XSTATUS_ERROR;
	}

    fprintf(xml_file,"\n</TestSet>");
	in_test_set=XFALSE;

	fclose (xml_file);
	return XSTATUS_OK;


}
/*============================================================================*/
XSTATUS REPORT_TermScript()
/*!<
  \Description: Write ending text of Script to file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 
{	 
	if (!xml_file_exist)
	{
		return XSTATUS_ERROR;
	}

	REPORT_PrintCurrentTime(SCRIPT_END);
	fprintf(xml_file,"\n</Script>");

	fclose (xml_file);
	return XSTATUS_OK;

}
/*============================================================================*/
XSTATUS REPORT_GenerateHtml()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 
{

	char temp_line[50];


	sprintf_s (html_file_name,sizeof (html_file_name), "%s\\%s.html", log_folder, file_name);
	
	if (( fopen_s(&html_file, html_file_name, "a+")) != 0)
	{	
		XAPP_Debug (XSTATUS_ERROR, "Can not create html file for report.");
		return XSTATUS_ERROR;
	}

	fputs ("<html>\n", html_file);
	fputs ("<head>\n", html_file);
	fputs ("<style type=\"text/css\">\n", html_file);
	fputs ("d1 {text-align: center}\n", html_file);
	fputs ("d2 {text-align: left}\n", html_file);
	fputs ("d3 {text-align: right}\n", html_file);
	fputs ("</style></head>\n", html_file);
	fputs ("<body>\n", html_file);
	fputs ("<img src=\"XTV.jpg\" >\n", html_file);
	fputs ("<script type=\"text/javascript\" src=\"xml_file.js\"></script>\n", html_file);
	fputs ("<script>\n", html_file);
	fputs ("var xml = new ActiveXObject(\"Microsoft.XMLDOM\")\n", html_file);
	fputs ("xml.async = false\n", html_file);
	sprintf_s (temp_line,sizeof (temp_line), "xml.load(\"%s.xml\")\n", file_name);
	fputs (temp_line, html_file);
	fputs ("var xsl = new ActiveXObject(\"Microsoft.XMLDOM\")\n", html_file);
	fputs ("xsl.async = false\n", html_file);
	fputs ("xsl.load(\"xsl_file.xsl\")\n", html_file);
	fputs ("document.write(xml.transformNode(xsl))\n", html_file);
	fputs ("</script></body></html>\n", html_file);

	fclose(html_file);

	return XSTATUS_OK;


}
/*============================================================================*/
XSTATUS REPORT_DisplayReport(XBOOL display_report)
/*!<
  \Description: 
  \Parameters: 			   
	  \- display_report
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 
{

	STARTUPINFO si;
    PROCESS_INFORMATION pi;
	char command [256]={0};

	if ((fopen_s(&xml_file, xml_file_name, "a+")) !=0)
	{	
		XAPP_Debug (XSTATUS_ERROR, "XML Report was not generated.");
		return XSTATUS_ERROR;
	}
	fclose(xml_file);

	GetStartupInfo(&si);

	sprintf_s (command,sizeof (command), "C:\\Program Files\\Internet Explorer\\iexplore.exe %s",  xml_file_name);

	if (display_report)
	{
    if( !CreateProcess(	NULL, 
						command, 
						NULL,           
						NULL,           
						FALSE,          
						DETACHED_PROCESS,  
						NULL,           
						NULL,            
						&si,            
						&pi ) ) 
    {
			XAPP_Debug( XSTATUS_ERROR, "CreateProcess (display xml report) failed (error: %d)\n", GetLastError() );
        return XSTATUS_ERROR;
    }
	}

	return XSTATUS_OK;
}
