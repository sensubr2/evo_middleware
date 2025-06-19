/******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             					                                                                                								    *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              						
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       				   
 * without whose prior written permission its contents must not be published,  				   
 * adapted or reproduced in any form or disclosed or issued to any third party.			    
 *******************************************************************************
 *                                                                             								   
 *  Project Name        	:  Dynamic_lite                                            						   
 *  Task/Module Name  :  AD			                        				   
 *  File Name           	:  dlunittest.c                                   				   
 *  Author             	:  vijayra                                        							   
 *  Originated          	:                                              								   
 *  Description         	:                                                      							   
 *                                                                           									   
 *****************************************************************************/

#include "type.h"
#include "apitype.h"
#include "apiofs.h"

#include "dltypes.h"
#include "dlunittest.h"

UBYTE*
FLASHFILE_FileHandle(_in_ UBYTE *resp_file_name, _out_ ULONG *resp_file_size)
{
    /* Todo: Update code when Fix is given in Simulator */
    #if defined(WIN32)
        extern FAT winfilesys[];
        FAT *file_system = winfilesys;
    #else
        extern const FAT filesys[];
        FAT *file_system = (FAT*)filesys;
    #endif
    UBYTE *file_data = NULL;
    UBYTE file_count = 0;

	DL_DBG(("FLASHFILE_FileHandle() <Getting the Flash File Handle for the given file name> resp_file_name =[%s]", resp_file_name));

    *resp_file_size = 0;
    /* Loop until to file system EOF */
    while((file_system != NULL) && (file_system->filename != NULL) && (resp_file_name != NULL))
    {
        /*Temp App Fix: Fix need to be Removed after file protocal supports */
        if((file_system->filename)[0] == '/')
        {
            file_count = 1;
        }

        if(strncmp((char*)&(file_system->filename[file_count]), (const char*)resp_file_name, 255) == 0)
        {
            file_data = (UBYTE*)(file_system->file_start);
            *resp_file_size = file_system->file_length;
            DL_DBG(("FLASHFILE_FileHandle() <Fetched file handle successfully>"));
            break;
        }
        file_system++;
    }

    return file_data;
}

DL_STATUS DROID_AD_Execute_TestSuite(ULONG testcase_id)
{
	DL_STATUS status = DL_ERROR;

	DL_DBG(("TestSuite_DL_AD : testcase_id = %d",testcase_id));
	switch(testcase_id)
		{
			case DL_AD_TESTCASE_1:
				{
					status = DL_ADTestCase_1(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_2:
				{
					status = DL_ADTestCase_2(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_3:
				{
					status = DL_ADTestCase_3(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_4:
				{
					status = DL_ADTestCase_4(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_5:
				{
					status = DL_ADTestCase_5(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_6:
				{
					status = DL_ADTestCase_6(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_7:
				{
					status = DL_ADTestCase_7(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_8:
				{
					status = DL_ADTestCase_8(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_9:
				{
					status = DL_ADTestCase_9(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_10:
				{
					status = DL_ADTestCase_10(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_11:
				{
					status = DL_ADTestCase_11(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_12:
				{
					status = DL_ADTestCase_12(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_13:
				{
					status = DL_ADTestCase_13(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_14:
				{
					status = DL_ADTestCase_14(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_15:
				{
					status = DL_ADTestCase_15(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_16:
				{
					status = DL_ADTestCase_16(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_17:
				{
					status = DL_ADTestCase_17(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_18:
				{
					status = DL_ADTestCase_18(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_19:
				{
					status = DL_ADTestCase_19(testcase_id);
				}
				break;
			case DL_AD_TESTCASE_20:
				{
					status = DL_ADTestCase_20(testcase_id);
				}
				break;
			default:
				DL_DBG(("TestSuite_DL_AD :Unsuppoted test case ID"));
				break;
		}
	return(status);
}
