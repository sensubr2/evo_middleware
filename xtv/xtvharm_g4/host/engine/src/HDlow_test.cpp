// test.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#define FS_LOW_TEST_APP		50

// system include files
#include <windows.h>
#include <stdlib.h>
#include <stdio.h>
#include "io.h"
// include common files for HD
#include "XtvTypes.h"
#include "XtvHDtest.h"
#include "HDlow_test.h"
#include "engine.h"

static XUCHAR test_gen_packet[XTV_GEN_BUFFER_SIZE] ;

void InitParssing(XUCHAR * buffer);
void ReplyParssing(XUCHAR * buffer);

//For sending log records to the GUI!
GUILogClass *globalGUILogObj;

/////////////////////////////////////////////////////////////
//
//
XSTATUS __stdcall XtvHD_LowTestPC(XUCHAR * path_name,GUILogClass *obj)
{
	XSTATUS stat;
	
	XUCHAR i = 0, *ptr_script_data , synchronize;
	XULONG script_len;
	XULONG app_id;
	XHANDLE fileHandle;
	XTV_HD_SCRIPT_COMMAND test_script;
	XUCHAR ch, line[MAX_LINE_LEN] ,*ptrline ;
	XULONG count_line =0 ,numBytesWritten;
	
	//For sending log records to the GUI!
	globalGUILogObj=obj;
	//Sample:       globalGUILogObj->AddScriptRecord((char*)String);


	ptr_script_data = (XUCHAR *)test_gen_packet;
	*ptr_script_data++ = TESTSCRIPTBEGIN;
	*ptr_script_data++ = TESTSESSIONBEGIN;//?????????

		
	
    fileHandle = (XHANDLE)CreateFile((const char *)path_name,GENERIC_READ ,FILE_SHARE_READ,         
                            NULL,  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL ,
                            NULL);
	

    if ( (XHANDLE)INVALID_HANDLE_VALUE == fileHandle)
    {
			
		XtvCloseRecordFile(fileHandle);
 		return X_ERROR;
    }
	

	ptrline = line;
	script_len = 2;
	for(;;)
	{
		
		BOOL res;
		int count_token =0;
		for(;;)
		{
			
			
			res = ReadFile((HANDLE)fileHandle,
							&ch, 
							1,
							&numBytesWritten,
							NULL);   
			if (!res)
			{
				stat = (unsigned short)GetLastError();
				if (ERROR_SUCCESS != res)
						return X_ERROR; 
			}

			if(numBytesWritten==0) //end file
			{
				if(count_line !=0)
				{
					XtvCloseRecordFile(fileHandle);
			//		ptr_script_data++;
					*ptr_script_data = TESTSCRIPTEND; 
					script_len++;
					//*pscript_len = script_len;


					//send script_data to IRD ?????????
					app_id = (XULONG)FS_LOW_TEST_APP;
					synchronize = 1; // Yes
					
					stat = SendMessageToIRD(app_id,script_len,0,0,test_gen_packet,synchronize);
						//reply
					if( stat==1) //time-out
					{
						//?????????????????????????
						SEND_DBNLog_MsgARGS(2,5," Test didn't pass - time out!!");
						
					}
					else //OK - reply from IRD
					{
						if(!test_gen_packet[0])
						{
							 SEND_DBNLog_MsgARGS(2,5,"Test Execution was failed");
							//error parsing
							 InitParssing((XUCHAR *)&test_gen_packet[1]);
							 ReplyParssing((XUCHAR *)&test_gen_packet[REPLY_OFFSET]);
						}
						else
						{
							SEND_DBNLog_MsgARGS(2,5,"Test Execution finished successfuly.");
							//OK - parsing
							InitParssing((XUCHAR *)&test_gen_packet[1]);
							ReplyParssing((XUCHAR *)&test_gen_packet[REPLY_OFFSET]);
						}
						
					}
				
					return X_OK; 

				}
				 else
					return X_ERROR;
			}
			if(ch=='\n')
			{
				line[count_token] = '\n';
				count_token++;
				
				break;
			}
			
			line[count_token] = ch;
			count_token++;
		}//for - get line

			
		stat = ParseLine((char *)&line[0], &test_script);
		if(stat ==X_ERROR)
			return X_ERROR; 
		
		
		if(stat!= X_NULL)
		{
			TranslTestCommand(ptr_script_data, &test_script);
			count_line++;
			ptr_script_data+= 9;//sizeof(XTV_HD_SCRIPT_COMMAND);
			script_len+= 9;// sizeof(XTV_HD_SCRIPT_COMMAND);
		}
		//next line
	}// for

	

 return X_OK;
	
}

//////////////////////////////////////////////////////////////////
//
//
void TranslTestCommand(XUCHAR *script_data, XTV_HD_SCRIPT_COMMAND *test_script)
{


	*script_data++ = test_script->opcode;
	
	*script_data++ = test_script->driveno;
	
	*script_data++ = test_script->blockno[0];//
	*script_data++ = test_script->blockno[1];//;
	*script_data++ = test_script->blockno[2];//;
	*script_data++ = test_script->blockno[3];

	*script_data++ = test_script->gener_mode;

	*script_data++ = test_script->count[0];
	*script_data++ = test_script->count[1];
	
}

/////////////////////////////////////////////////////////////////////
//
//
XSTATUS XtvCloseRecordFile(XHANDLE handle)
{
	
    if (!CloseHandle((HANDLE)handle)) {
	   
	   return X_ERROR;
	}
	return X_OK;
}


/*****************************************************************************
 *
 * Name: key_type.
 *
 * Purpose: Converts string to enum.
 *
 * Parameters: const char * - key - input string.
 *
 * Returns: enum SCENARIO_KEY.
 *
 ****************************************************************************/
XTV_HDLL_COMMAND key_type(const char *key)
{
   if (strcmp(key, "WRITE") == 0)         return (XTV_HDLL_COMMAND)WRITE_LOW;
   if (strcmp(key, "READ") == 0)          return (XTV_HDLL_COMMAND)READ_LOW;
   if (strcmp(key, "FORMAT") == 0)        return (XTV_HDLL_COMMAND)FORMAT_LOW;
   if (strcmp(key, "DELETE") == 0)		  return (XTV_HDLL_COMMAND)DELETE;
   if (strcmp(key, "CMP") == 0)			  return (XTV_HDLL_COMMAND)CHECK;
   if (strcmp(key, "ERASE") == 0)         return (XTV_HDLL_COMMAND)ERASE_LOW;
   if (strcmp(key, "INIT") == 0)          return (XTV_HDLL_COMMAND)INIT_LOW;
   if (strcmp(key, "OPEN") == 0)          return (XTV_HDLL_COMMAND)OPEN_LOW;
   if (strcmp(key, "CLOSE") == 0)         return (XTV_HDLL_COMMAND)CLOSE_LOW;
   if (strcmp(key, "FLUSH") == 0)		  return (XTV_HDLL_COMMAND)FLUSH_LOW;
   if (strcmp(key, "REMARK") == 0)		  return (XTV_HDLL_COMMAND)REMARK;
   if (strcmp(key, "END_SESSION") == 0)		  return (XTV_HDLL_COMMAND)END_SESSION;
   
   return (XTV_HDLL_COMMAND)NON_KEY;

} // key_type
/*****************************************************************************
 *
 * Name: parse_scenario.
 *
 * Purpose: Parse test script input line.
 *
 * Parameters: char *           - line - input line.
 *             scenario_type ** - hd_sc - output script data structure.
 *
 * Returns: if line parsed
 *             return True
 *          else return False
 *          
 *          On error if cancel was pressed return sc = NULL 
 *
 ****************************************************************************/
XSTATUS ParseLine(char *line, XTV_HD_SCRIPT_COMMAND *hd_sc)
{
    char *txt_ptr,txt[MAX_LINE_LEN], text[MAX_LINE_LEN];
	char seps[]   = " ,&\t\n";
	XUSHORT cnt;

	strnset(text, '\0', MAX_LINE_LEN);
    strcpy(text, line);
    // read scenario name
    while (*line == ' ') line ++; 

	txt_ptr = &txt[0];
	// Check if this an empty line
    if ((txt_ptr = strtok(line, seps)) == NULL) {
		
 		return X_NULL;
	} // if
	
   
	// Check if KeyWord is legal

    if ((hd_sc->opcode = key_type(txt_ptr)) == NON_KEY) {
            ////sprintf(txt, " Unrecognized symbol  %s",  txt);
	        return X_NULL;
    } // if

    // read scenario description
    switch (hd_sc->opcode) {
        case REMARK:
        case END_SESSION:
            return X_NULL;

        case WRITE_LOW:
		case READ_LOW:
		case DELETE:
			// Get Argument hd_sc->driveno;
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  txt_ptr);
				return X_ERROR;
			} // if
			
			hd_sc->driveno = (UCHAR)atoi( txt_ptr);

			
			// Get Argument hd_sc->blockno;
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  txt_ptr);
				return X_ERROR;
			} // if
			int notmp;
			 
			notmp = atol( txt_ptr);
			hd_sc->blockno[0] = (XUCHAR)((notmp&0xFF000000)>>24);;
			hd_sc->blockno[1] = (XUCHAR)((notmp&&0xFF000000)>>16);
			hd_sc->blockno[2] = (XUCHAR)((notmp&0xFF00)>>8);
			hd_sc->blockno[3] = (XUCHAR)(notmp&0x00FF);
		
			// Get Argument hd_sc->count;
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  text);
				return X_ERROR;
			} // if
					
			cnt = atoi( txt_ptr);
			hd_sc->count[0] = (XUCHAR)((cnt&0xFF00)>>8);
			hd_sc->count[1] = (XUCHAR)(cnt&0x00FF); 

		
			if(hd_sc->opcode==WRITE_LOW)
			// Get Argument hd_sc->gener_mode
			{
				if ((txt_ptr = strtok(NULL,seps)) == NULL) {
				
					//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  text);
					return X_ERROR;
				} // if
				hd_sc->gener_mode = (XUCHAR)atoi( txt_ptr);
			}
			else
				hd_sc->gener_mode = 0;
			return X_OK;

		case CHECK:
            hd_sc->driveno = 0;
            
			hd_sc->blockno[0] = 0;
			hd_sc->blockno[1] = 0;
			hd_sc->blockno[2] = 0;
			hd_sc->blockno[3] = 0;

			// Get Argument hd_sc->count;
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  text);
				return X_ERROR;
			} // if
					
			cnt = atoi( txt_ptr);
			hd_sc->count[0] = (XUCHAR)((cnt&0xFF00)>>8);
			hd_sc->count[1] = (XUCHAR)(cnt&0x00FF); 

		
			// Get Argument hd_sc->gener_mode
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  text);
				return X_ERROR;
			} // if
			hd_sc->gener_mode = (XUCHAR)atoi( txt_ptr);

            return X_OK;

        case FORMAT_LOW :
            // Get Argument hd_sc->driveno;
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  text);
				return X_ERROR;
			} // if
			
			hd_sc->driveno = (XUCHAR)atoi( txt_ptr);
			
			hd_sc->blockno[0] = 0;
			hd_sc->blockno[1] = 0;
			hd_sc->blockno[2] = 0;
			hd_sc->blockno[3] = 0;
			hd_sc->gener_mode = 0;
			hd_sc->count[0] = 0;
			hd_sc->count[1] = 0;

			return X_OK;


        case INIT_LOW:
			
            			
			hd_sc->driveno = 0;
		  	hd_sc->blockno[0] = 0;
			hd_sc->blockno[1] = 0;
			hd_sc->blockno[2] = 0;
			hd_sc->blockno[3] = 0;
			hd_sc->gener_mode = 0;
			hd_sc->count[0] = 0;
			hd_sc->count[1] = 0;


			return X_OK;


        case OPEN_LOW:
		case CLOSE_LOW:
             // Get Argument hd_sc->driveno;
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  txt_ptr);
				return X_ERROR;
			} // if
			
			hd_sc->driveno = (XUCHAR)atoi( txt_ptr);
			
			hd_sc->blockno[0] = 0;
			hd_sc->blockno[1] = 0;
			hd_sc->blockno[2] = 0;
			hd_sc->blockno[3] = 0;
			hd_sc->gener_mode = 0;
			hd_sc->count[0] = 0;
			hd_sc->count[1] = 0;
			return X_OK;

        case FLUSH_LOW:
			 // Get Argument hd_sc->driveno;
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  text);
				return X_ERROR;
			} // if
			
			hd_sc->driveno = (XUCHAR)atoi( txt_ptr);
			
			hd_sc->blockno[0] = 0;
			hd_sc->blockno[1] = 0;
			hd_sc->blockno[2] = 0;
			hd_sc->blockno[3] = 0;
			hd_sc->gener_mode = 0;
			hd_sc->count[0] = 0;
			hd_sc->count[1] = 0;
			return X_OK;
		case ERASE_LOW:
            // Get Argument hd_sc->driveno;
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  text);
				return X_ERROR;
			} // if
			
			hd_sc->driveno = (XUCHAR)atoi( txt_ptr);
			
			// Get Argument hd_sc->blockno;
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  text);
				return X_ERROR;
			} // if
			
			
			notmp = atol( txt_ptr);
			hd_sc->blockno[0] = (XUCHAR)((notmp&0xFF000000)>>24);;
			hd_sc->blockno[1] = (XUCHAR)((notmp&&0xFF000000)>>16);
			hd_sc->blockno[2] = (XUCHAR)((notmp&0xFF00)>>8);
			hd_sc->blockno[3] = (XUCHAR)(notmp&0x00FF);
		
			// Get Argument hd_sc->count
			if ((txt_ptr = strtok(NULL,seps)) == NULL) {
			
				//sprintf(txt_ptr, " SET_DATA Missing argument  %s",  text);
				return X_ERROR;
			} // if
			
			cnt = atoi( txt_ptr);
			hd_sc->count[0] = (XUCHAR)((cnt&0xFF00)>>8);
			hd_sc->count[1] = (XUCHAR)(cnt&0x00FF); 

			return X_OK;
		}//switch 
		
    return X_OK;
} // parse_script


void InitParssing(XUCHAR * buffer)
{

	XHddLow_DRIVE_INFO *ptr_info;
	
	ptr_info = (XHddLow_DRIVE_INFO *)buffer;
	SEND_DBNLog_MsgARGS(2,5," Test Init");
	SEND_DBNLog_MsgARGS(10,3,"StructureSize=%d SectorSize=%d NumCylinders=%d NumHeads= %d",ptr_info->StructureSize,ptr_info->SectorSize,ptr_info->NumCylinders,ptr_info->NumHeads);
	SEND_DBNLog_MsgARGS(10,3,"TotalLba=%l SectorSize=%d MediaDescriptor=%d AllocationUnit= %d",ptr_info->TotalLba,ptr_info->SecPTrack,ptr_info->MediaDescriptor,ptr_info->AllocationUnit);
	return;
}
void ReplyParssing(XUCHAR * buffer)
{
	SEND_DBNLog_MsgARGS(2,5," Test Reply");
	//???????????????????
	return;
}