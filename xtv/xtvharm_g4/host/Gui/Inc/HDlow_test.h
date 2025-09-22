/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2001
	All rights reserved

	Project:		XTV
	Module:			XTVHDtest
	File:			XtvLoginScriptParser.h
	Author:			Ora Tchernjak
	Date:			15/07/2001

	Description:	test for Low level HD interface
	History:

****************************************************************************/
#ifndef _XTVTESTSCRIPTPARSER_H
#define _XTVTESTSCRIPTPARSER_H

#ifdef AsDll 
//#define DllImport    __declspec( dllimport )
#define DllExport    __declspec( dllexport )
#else
//#define DllImport    
#define DllExport    
#endif



#define TESTSCRIPTEND 57
#define TESTSESSIONBEGIN 58
#define TESTSCRIPTBEGIN 56
#define MAX_LINE_LEN	100
#define XTV_GEN_BUFFER_SIZE		500
#define  REPLY_OFFSET 18 //0byte = ok/notok, 1-16 - INIT,17- reply)

#define CRITICAL_ERROR_ABORT    1

#define X_NULL 2
/*************************************************************************/
/**** Type Definitions                                                ****/
/*************************************************************************/

typedef struct {
	XUCHAR opcode;
	XUCHAR driveno;
	XUCHAR blockno[4];
	XUCHAR gener_mode;
	XUCHAR count[2];
}XTV_HD_SCRIPT_COMMAND;

#define  MAX_SIZE_HD 50000

//opcode

typedef enum SCENARIO_KEY {NON_KEY, WRITE_LOW,READ_LOW,CHECK,FORMAT_LOW,INIT_LOW,
OPEN_LOW,CLOSE_LOW,ERASE_LOW,FLUSH_LOW,REMARK,END_SESSION} XTV_HDLL_COMMAND;


XTV_HDLL_COMMAND key_type(const char *key);

#ifdef __cplusplus
extern "C"
{
#endif

class GUILogClass
{
public:
	virtual void AddScriptRecord(char *record)=0;
};

//global
DllExport XSTATUS __stdcall  XtvHD_LowTestPC(XUCHAR * path_name,GUILogClass *obj);

#ifdef __cplusplus
}
#endif


XSTATUS XtvHD_LowTestIRD(XUCHAR * test_script);

////////////////////////////////////////////////////
//function for PC

XSTATUS  XtvCloseRecordFile(XHANDLE handle);
void     TranslTestCommand(XUCHAR *script_data, XTV_HD_SCRIPT_COMMAND *test_script);
XSTATUS  ParseLine(char *line, XTV_HD_SCRIPT_COMMAND *hd_sc);
////////////////////////////////////////////////////
//function for IRD
XSTATUS  ParserTestScript(int num);
void test_generator(XUCHAR gen_mode,void *buffer ,XUSHORT count);
//XSTATUS  XTV_TestLowOpen(int driveno, XHddLow_DRIVE_INFO* pinfo);
XSTATUS  XTV_TestLowClose(int driveno);
XSTATUS  XTV_TestLowRead(int driveno, XULONG blockno, void *buffer, XUSHORT count);
XSTATUS  XTV_TestLowWrite(int driveno, XULONG blockno , XUCHAR gen_mode,XUSHORT count);
XSTATUS  XTV_TestCheck( XUCHAR gen_mode, void *read_buf, XUSHORT count);

#endif _XTVTESTSCRIPTPARSER_H
