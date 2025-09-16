// NFFParser.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include "xtvStubs.h"

#include <windows.h>
#include <ctime>

#include "Index_parser.h"
#include "pmt_parser.h"


#include "index_converter.h"

#include "index_converter_common.h"

#include <iostream>
#include <fstream>
#include <string>

using namespace std;

char ExternalTestPmtBuffer[1024];

XBOOL endTest = XFALSE;
bool noMoreAPICalls;

void ICcallBackTest (_in_ void* tag, _in_ INDEX_CONVERTER_CALLBACK_EVENT event, _in_ XSTATUS stat);
void testIndexConverter();
void testTocParser();

int _tmain(int argc, _TCHAR* argv[])
{
	cout << "begin time:" << clock() << '\n';
	//testTocParser();

	testIndexConverter();
		while (endTest == XFALSE) {}
		
	return 0;
}


void ICcallBackTest (_in_ void* tag, _in_ INDEX_CONVERTER_CALLBACK_EVENT event, _in_ XSTATUS stat)
{
	void* _tag = tag;
	INDEX_CONVERTER_CALLBACK_EVENT _event = event;
	XSTATUS _stat = stat;

	XDEBUG_ASSERT(event != E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR);

	LogFile.flush();
	
	if (noMoreAPICalls) {
		cout << "end time:" << clock() << '\n';
		endTest = XTRUE;
	}
}

//#define INDEX_OBJ_FILE_NAME "large_oecm_file_index.nff"
//#define INDEX_OBJ_FILE_NAME "2.2.0.10_encrypted.indexobj"
#define INDEX_OBJ_FILE_NAME "bdl_3_3_pad.1.io" /* with ENDOFMEDIA */

#define LOG_FILE_PATH ".\\log.txt"


void testIndexConverter() {

	noMoreAPICalls = false;
	

	LogFile.open(LOG_FILE_PATH, ios::out);
	LogFile.clear();

    

	XSTATUS stat = X_OK;

	INDEX_CONVERTER_FS_INFO fsInfo;
	
	strcpy((char*)fsInfo.indexFilePath,".\\Debug\\"INDEX_OBJ_FILE_NAME);
	
	
	INDEX_CONVERTER_VERIFIER_INFO verifierInfo = {"asset id",9,"fecm",5,"url",XTRUE,7};
	
	INDEX_CONVERTER_MD_INFO mdInfo = {"yehuda", 188*1000};
	INDEX_CONVERTER_CALLBACK callback = ICcallBackTest;
	void* tag = (void*)15;

	//////for clear
	//strcpy((char*)fsInfo.indexFilePath,"I:\\NFFParser\\NFFParser\\Debug\\Clearindex.nff");
	//verifierInfo.isFecmValid = XFALSE;
	//for clear

	INDEX_CONVERTER_Init();


	stat = INDEX_CONVERTER_Convert(fsInfo,verifierInfo,mdInfo,ICcallBackTest,tag);

		
	
	//Sleep(10000); // so error happendr
	//stat = INDEX_CONVERTER_Convert(fsInfo,verifierInfo,mdInfo,ICcallBackTest,tag);
	

	/* Suspend */
	
	//Sleep(10000); /*this controls the stage of PP that will be aborted*/
	//stat = INDEX_CONVERTER_Abort();
	
	/* Resume */

	//Sleep(1000); /* so abort is over */
	//stat = INDEX_CONVERTER_Convert(fsInfo,verifierInfo,mdInfo,ICcallBackTest,tag);

	
	/* this has to be the last line of the function */
	noMoreAPICalls = true;
}

/*
void testPmtParser() {
	XSTATUS stat = X_OK;


	INDEX_PARSER_CONTEXT context;

	PMT_PARSER_PMT pmt;
	PMT_PARSER_CONTEXT pmtCont;

	
#define BUFFSIZE_PMT 1000
char buffOne[BUFFSIZE_PMT];
	// basic file operations

int j = 0;

   
ifstream::pos_type size;
char * buff;


  //ifstream file ("C:\\Projects\\NFFParser\\NFFParser\\Debug\\new2.nff", ios::in|ios::binary|ios::ate);
ifstream file ("I:\\NFFParser\\NFFParser\\Debug\\longpmt.bin", ios::in|ios::binary|ios::ate);
  if (file.is_open())
  {
    size = file.tellg();
    buff = new char [size];
    file.seekg (0, ios::beg);
    file.read (buff, size);
    file.close();

    cout << "the complete file content is in memory";

    //delete[] memblock;
  }
  else cout << "Unable to open file";

  int maxBytes = (int)size.seekpos();
  maxBytes = (maxBytes > BUFFSIZE_PMT) ? BUFFSIZE_PMT : maxBytes;
  memcpy(buffOne,buff,maxBytes);

memcpy(ExternalTestPmtBuffer,buff,maxBytes);


	context.gen.buff = buffOne;
	context.gen.buffSize = BUFFSIZE_PMT;
	context.gen.offset = 0;
	context.gen.partialNumBytes = 0;
	context.state = INDEX_PARSER_STATE_START;

	pmtCont.gen = context.gen;
    pmtCont.state = PMT_PARSER_STATE_START;

	int i = 0;
	
	do {
		//buffOne[0] = buff[i];
		pmtCont.gen.offset = 0;
		stat = PMT_PARSER_GetPmt(&pmt,&pmtCont);
		i++;

		
	} while (stat == E_INDEX_CONVERTER_ERROR_PARSER_OUT_OF_BUFF);
}


void testIndexParser() {

	XSTATUS stat = X_OK;
	INDEX_PARSER_HEADER header;
	INDEX_PARSER_INDEX index;
	INDEX_PARSER_CONTEXT context;

#define BUFFSIZE_INDEX  40000
char buffOne[BUFFSIZE_INDEX];
	// basic file operations

int j = 0;

   
ifstream::pos_type size;
char * buff;


  ifstream file ("I:\\NFFParser\\NFFParser\\Debug\\dump.nff", ios::in|ios::binary|ios::ate);

  if (file.is_open())
  {
    size = file.tellg();
    buff = new char [size];
    file.seekg (0, ios::beg);
    file.read (buff, size);
    file.close();

    cout << "the complete file content is in memory";

    //delete[] memblock;
  }
  else cout << "Unable to open file";
  
  int maxBytes = (int)size.seekpos();
  maxBytes = (maxBytes > BUFFSIZE_INDEX) ? BUFFSIZE_INDEX : maxBytes;
  memcpy(buffOne,buff,maxBytes);

	context.gen.buff = buffOne;
	context.gen.buffSize = BUFFSIZE_INDEX;
	context.gen.offset = 0;
	context.gen.partialNumBytes = 0;
	context.state = INDEX_PARSER_STATE_START;

	int i = 0;
	
	do {
		//buffOne[0] = buff[i];
		context.gen.offset = 0;
		stat = INDEX_PARSER_GetHeader (&header,&context);
		i++;
	} while (stat == E_INDEX_CONVERTER_ERROR_PARSER_OUT_OF_BUFF);


for (unsigned int f=0; f<header.indexLoopCount; f++) {
		stat = INDEX_PARSER_GetNextEvent(&index,&context);
	}
}
*/


