/*============================================================================
=  Copyright (c) 1995 - 2005 : NDS Limited
=
=  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
\=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.  
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied. 
==============================================================================
=
=  Project Name 		:	NSK2 
=  Task/Module Name		:	NSK2 282 glue
=  File Name			:	282_glue.c
=  Author				:	Esthy Shemesh
=  Creation Date		:	November 2010
=
=  Description			:	This file contains the 282 glue for NSK2 
=
============================================================================*/
/*#include "compile.h"*/


#include <stdio.h>
#include <string.h>


#include "ndstypes.h"
#include "highcard.h"
#include "highhdi3.h"
#include "highcard.h"
/*#include "cfg_dflt.h"*/




#include "nsk2hdi.h"
#include "nsk2hdi_3014.h"

#include "highhdi282.h"
#include "nskmapi.h"
#include "dveros.h"
#include "porting.h"


/*#define NDS_OS_NSKGLUE_TASK_PRIORITY        0x05*/
#define NDS_OS_NSKGLUE_PROC_STACK_SIZE      8192
#define NDS_OS_NSKGLUE_PROC_SIG_QUEUE_SIZE  0 

#define NSK2HDI_ROOT_DEVICE_ID_DUMMY        0x01000000

#if 0
#define NSK2HDI_DEBUG_PRINT printf
#else
#define NSK2HDI_DEBUG_PRINT 
#endif

#if 0
#define BDBG_MSG(x) printf x 
#else
#define BDBG_MSG(x)
#endif
NSK2HDI_HANDLE cmt_device_handle;
extern NSK2HDI_DEVICE_ID nskm_device_id;


static CONNECTION_INFO          connection_info[MAX_XCONNECTIONS];
static NSK2HDI_FTABLE           v_table;
static NSK2HDI_CHILD_DEVICE     soc_device;
static NSK2HDI_GROUP_INFO       groups_info[NSK2HDI_MAX_GROUPS_NUM];
static NDS_ULONG                desc_algo_type = 0; 
static NDS_ULONG                harm_group_num = 0;
NSK2HDI_GROUP_INFO              m2m_groups_info[NSK2HDI_MAX_GROUPS_NUM];
NSK2HDI_DEVICE_ID               DMA_DeviceID = 0;

void                  NSK2HDI_GetVtable(NSK2HDI_FTABLE * nskm_vtable);
NSK2HDI_STATUS        NSK2HDI_NOTIFY_EVENT_FN(unsigned int  nsk_handle, unsigned int  event_id, unsigned long event_param);
NDS_STATUS            HDX_ExtendedSetDescrambler(NDS_ULONG   x_connection,
                                                 NDS_USHORT  stream_pid,
                                                 int         descrambling_key_length,
                                                 NDS_BYTE    *descrambling_key_descrip,
                                                 NDS_ODDEVEN key);
NDS_STATUS            HDX_StopDescrambler(NDS_ULONG x_connection, NDS_USHORT stream_pid);
NDS_STATUS            HDX_DefineDescramblerType(NDS_ULONG   x_connection, NDS_BYTE descrambler_type);
NDS_STATUS            HDX_SetCaValue(unsigned long x_connection, NDS_BYTE ca_value);


static void           NSK2HDI_InitThread(void *dummy);
static void           NotifyAccessTimeout(unsigned long lock_handle, unsigned long nsk_status_flags, unsigned long param);

static NSK2HDI_STATUS GetXConnectionIndex(NDS_ULONG x_connection, NDS_ULONG * index);
static NSK2HDI_STATUS GetCMChannelIndex(CONNECTION_INFO * xconn, NDS_USHORT pid, NDS_ULONG* cm_index);
static NSK2HDI_STATUS AllocateCMChannelIndex(CONNECTION_INFO * xconn, NDS_ULONG *cm_index);
static void           RemoveCMChannel(NDS_ULONG xcon_index, NDS_ULONG cm_index);

static NSK2HDI_STATUS PrepareLoadKeyCommand(NDS_UBYTE *descrip_list, NDS_ULONG descrip_length, NDS_UBYTE *input_data,
                                            NDS_ULONG *data_len,     NDS_ULONG *command);
static NSK2HDI_STATUS GetNextDescriptor(NDS_UBYTE *descrip_list, NDS_ULONG list_descrip_len, NDS_ULONG descrip_offset, 
                                        NDS_ULONG  descrip_tag,  NDS_UBYTE **descriptor,     NDS_ULONG *desc_len, NDS_ULONG *new_descrip_offset);
static NSK2HDI_STATUS GetGroupDescField(NDS_UBYTE *descrip_list, NDS_ULONG list_descrip_len, 
										NDS_ULONG  descrip_tag,  NDS_ULONG *field);


static void           CreateVtable(NSK2HDI_VTABLE * vtable);

/******************************************************************************
 * Name         NotifyAccessTimeout        
 *
 * Description  This function is called in case timeout occurs 
 *
 * In Params    lock_handle        
 *              nsk_status_flags
 *              param
 *
 * Out Params   None
 *
 * Return value  HD_OK, HD_INCORRECT_VALUES, HD_RESOURCE_FAIL 
 *
 * Direction     Called by Verifier
 ******************************************************************************/
static void NotifyAccessTimeout(unsigned long lock_handle, unsigned long nsk_status_flags, unsigned long param)
{

    unsigned int    nsk_status;

    NSK2HDI_DEBUG_PRINT("NotifyAccessTimeout: handle=%lx, NSK Busy=%d\n", lock_handle, (nsk_status_flags & NSKM_NSK_STATUS_BUSY_MASK) ? 1 : 0);

    nsk_status = NSKM_Reset(nskm_device_id, NSKM_RESERVED_LOCK_HANDLE);

}/*NotifyAccessTimeout*/




/******************************************************************************
 * Name         GetXConnectionIndex        
 *
 * Description  gets the index of the required x_connection. In case it doesn't 
 *              appear, adding it to the data structure
 *
 * In Params    x_connection  Identifier of the data stream containing CA related packets
 *
 * Out Params   index         will be set with the index of the required xconnection 
 *                            or the next available one
 *
 * Return       NSK2HDI_STATUS_OK or NSK2HDI_STATUS_FAILED    
 *
 ******************************************************************************/
static NSK2HDI_STATUS GetXConnectionIndex(NDS_ULONG x_connection, NDS_ULONG * index) /*TBD Esthy  - check if mutex is required*/
{

    NSK2HDI_STATUS status = NSK2HDI_STATUS_FAILED;
    
    int i, available_entry = -1;
    
    for(i = 0; i < MAX_XCONNECTIONS; i++) 
    {
    /*
        printf("i= %d, xconnection = %x, search = %x\n", i, connection_info[i].x_connection, x_connection);
*/
        if(x_connection == connection_info[i].x_connection)
        {
            (*index) = i;
			NSK2HDI_DEBUG_PRINT("GetXConnectionIndex:: x_connection was found at index = %d\n", i);

            return NSK2HDI_STATUS_OK;
        }

        if(connection_info[i].x_connection == HD_INVALID_CONNECTION)
        {
            available_entry = i;
			break;
        }
    }

    /*
     *  Setting the x_connection in an available entry
     */
    if(available_entry != -1)
    {
        connection_info[available_entry].x_connection = x_connection;
        (*index) = available_entry;
	    NSK2HDI_DEBUG_PRINT("GetXConnectionIndex:: x_connection was not found. next available index = %d\n", available_entry);
        status = NSK2HDI_STATUS_OK;
    }
    else
    {
		NSK2HDI_DEBUG_PRINT("GetXConnectionIndex:: there isn't any available entry to locate x_connection\n");
    }
    
    
    return status;

}/*GetXConnectionIndex*/



/******************************************************************************
 * Name         GetCMChannelIndex        
 *
 * Description  gets the index of the required cm_channel.
 *
 * In Params    xconn     pointer to the x_connection data structure
 *              pid         
 *
 * Out Params   cm_index  will be set with the required CM channel index
 *
 * Return value NSK2HDI_STATUS_OK, NSK2HDI_STATUS_FAILED
 *
 ******************************************************************************/
static NSK2HDI_STATUS GetCMChannelIndex(CONNECTION_INFO * xconn, NDS_USHORT pid, NDS_ULONG* cm_index) /*TBD Esthy  - check if mutex is required*/
{   
    NDS_ULONG i;

    
    for(i = 0; i < xconn->CurrentChannelIndex; i++) 
    {  
		if(pid == xconn->cm_channel[i].pid)
        {
             (*cm_index) = i;
			 NSK2HDI_DEBUG_PRINT("GetCMChannelIndex:: the required cmchannel index is %d\n", (*cm_index));
             return NSK2HDI_STATUS_OK;
        }
    }

	NSK2HDI_DEBUG_PRINT("GetCMChannelIndex:: channel was not found\n");

    return NSK2HDI_STATUS_FAILED;

}/*GetCMChannelIndex*/




/******************************************************************************
 * Name         AllocateCMChannelIndex        
 *
 * Description  Allocate a new CM channel in the XCONNECTION data structure 
 *
 * In Params    xconn     pointer to the x_connection data structure
 *
 * Out Params   cm_index  will be set with the allocated CM channel index
 *
 * Return value NSK2HDI_STATUS_OK, NSK2HDI_STATUS_FAILED
 *
 ******************************************************************************/
static NSK2HDI_STATUS AllocateCMChannelIndex(CONNECTION_INFO * xconn, NDS_ULONG *cm_index) 
{
    /*
     *  Make sure that there is channel to allocate
     */
    if (xconn->CurrentChannelIndex < MAX_CHANNELS)
    {
        (*cm_index) = xconn->CurrentChannelIndex;
        xconn->cm_channel[xconn->CurrentChannelIndex].pid = HD_INVALID_PID;
        xconn->CurrentChannelIndex++;
        NSK2HDI_DEBUG_PRINT("AllocateCMChannelIndex:: the new cmchannel index is %d\n", (*cm_index));             
        return NSK2HDI_STATUS_OK;
    }

    NSK2HDI_DEBUG_PRINT("AllocateCMChannelIndex:: no entry was found\n");
    
    return NSK2HDI_STATUS_FAILED;

}/*AllocateCMChannelIndex*/


/******************************************************************************
 * Name         RemoveCMChannel        
 *
 * Description  Removing the required cm_Channel index from the cm_channel data
 *              structure and re-arranging it
 *
 * In Params    xcon_index Index of the x_connection in XCONNECTION data structure
 *              cm_index   Index to the cm_channel that should be removed
 *
 * Out Params   None
 *
 * Return value None
 *
 ******************************************************************************/
static void RemoveCMChannel(NDS_ULONG xcon_index, NDS_ULONG cm_index) /*TBD Esthy  - check if mutex is required*/
{

    if(connection_info[xcon_index].CurrentChannelIndex > 0)
    {       
        /*
         *  Handling the case that cm_index is the last index differently
         */
        if(cm_index != (connection_info[xcon_index].CurrentChannelIndex - 1))
        {
            memmove(&connection_info[xcon_index].cm_channel[cm_index], 
                &connection_info[xcon_index].cm_channel[cm_index + 1], 
                sizeof(CM_CHANNEL)*(connection_info[xcon_index].CurrentChannelIndex - cm_index - 1));
        }
        memset(&connection_info[xcon_index].cm_channel[connection_info[xcon_index].CurrentChannelIndex - 1], 0, sizeof(CM_CHANNEL));
        
        connection_info[xcon_index].CurrentChannelIndex--;

        NSK2HDI_DEBUG_PRINT("RemoveCMChannel:: Removed channel index %d the number of allocated channels is: %d\n",cm_index, connection_info[xcon_index].CurrentChannelIndex);
       
    }

    if(connection_info[xcon_index].CurrentChannelIndex == 0)
    {       
        /*
         *  If there are no more channels attached to the xconnection,
         *  "closing" the x_connection by setting its value to init val
         */
        connection_info[xcon_index].x_connection = HD_INVALID_CONNECTION;
        NSK2HDI_DEBUG_PRINT("RemoveCMChannel:: Dealocating the x_connection  - there are no related channels\n");

    }

}/*RemoveCMChannel*/



/******************************************************************************
 * Name         GetGroupDescField        
 *
 * Description  Gets a specific descriptor from the group descriptors 
 *
 * In Params    descrip_list        list of the descriptors          
 *              list_descrip_len    the length of the descriptors list
 *              descrip_tag         The required descriptor tag
 *
 * Out Params   field               Will be set with the field of the required descriptor
 *                                  descriptor tag
 *
 * Return value NSK2HDI_STATUS_OK or NSK2HDI_STATUS_FAILED 
 *
 * Note: since the current supported descriptors are all 4 byte length field is implemented as NDS_ULONG
 ******************************************************************************/
static NSK2HDI_STATUS GetGroupDescField(NDS_UBYTE *descrip_list, NDS_ULONG list_descrip_len, 
										NDS_ULONG  descrip_tag,  NDS_ULONG *field)
{
	NDS_ULONG descrip_offset = 0;

	while(descrip_offset > list_descrip_len)
	{
		if(descrip_tag == descrip_list[0])
		{	
			(*field) = (NDS_ULONG)(((NDS_ULONG) descrip_list[descrip_offset + 2] << 24) + 
				                   ((NDS_ULONG) descrip_list[descrip_offset + 3] << 16) +
								   ((NDS_ULONG) descrip_list[descrip_offset + 4] << 8 ) +
								   ((NDS_ULONG) descrip_list[descrip_offset + 5]     ));

			NSK2HDI_DEBUG_PRINT("GetGroupDescField::descriptor tag %d was found the desc field = %d\n",descrip_tag, *field);
			
			return NSK2HDI_STATUS_OK;
		}

		descrip_offset = descrip_offset + descrip_list[1] + 4;

	}

	NSK2HDI_DEBUG_PRINT("GetGroupDescField::descriptor tag %d was not found\n",descrip_tag);

	return NSK2HDI_STATUS_FAILED;

}/*GetGroupDescField*/



/******************************************************************************
 * Name         GetNextDescriptor        
 *
 * Description  Gets the descriptor scheme 
 *
 * In Params    descrip_list        list of the descriptors          
 *              list_descrip_len    the length of the descriptors list
 *              descrip_offset      offset to start the search of the required tag descriptor
 *              descrip_tag         The required descriptor tag
 *
 * Out Params   descriptor          Will be set with the first scanned descriptor with the required
 *                                  descriptor tag
 *              desc_len            will be set with the length of the descriptor
 *              new_descrip_offset  the index offset of the descriptor whihc was found
 *
 * Return value NSK2HDI_STATUS_OKNSK or 2HDI_STATUS_FAILED 
 *
 ******************************************************************************/
static NSK2HDI_STATUS GetNextDescriptor(NDS_UBYTE *descrip_list, NDS_ULONG list_descrip_len, NDS_ULONG descrip_offset, 
                                        NDS_ULONG  descrip_tag,  NDS_UBYTE **descriptor,      NDS_ULONG *desc_len, NDS_ULONG *new_descrip_offset)
{

    NSK2HDI_STATUS status = NSK2HDI_STATUS_FAILED;


	if ((!descrip_list) || (!list_descrip_len))
	{
		NSK2HDI_DEBUG_PRINT("GetNextDescriptor:: failure - descriptor list is empty");
		return NSK2HDI_STATUS_FAILED;
	}

	(*new_descrip_offset) = descrip_offset;
    
    while((*new_descrip_offset) < list_descrip_len) 
    {
        (*desc_len) = (NDS_ULONG)descrip_list[(*new_descrip_offset) + 1];

        /*
         *  Looking for the required descriptor tag 
         */
        if((NDS_ULONG)descrip_list[(*new_descrip_offset)] == descrip_tag) 
        {
            (*descriptor) = &descrip_list[(*new_descrip_offset)];

            NSK2HDI_DEBUG_PRINT("GetNextDescriptor:: required descriptor tag %d was found at index %d\n", descrip_tag, (*new_descrip_offset));

            status = NSK2HDI_STATUS_OK;

            return status;
        } 
        else 
        {           
            /*Pointing to the next descriptor tag*/
            (*new_descrip_offset) = (*new_descrip_offset) + (*desc_len) + 2;
        }
    }

    return status;

}/*GetNextDescriptor*/


 
 
 /******************************************************************************
 * Name         PrepareLoadKeyCommand        
 *
 * Description  Prepares the parameters for the load key command. 
 *
 * In Params    descrip_list    list of the descriptors
 *              descrip_length  the length of the descriptors list
 *
 * Out Params   input_data      will be set with he keys descriptors (input for the load key execute command)            
 *              data_len        the length of data given as parameter to the command
 *              command         command opcode
 *                               
 *
 * Return value  status          NSK2HDI_STATUS_OK, NSK2HDI_STATUS_FAILED
 *
 ******************************************************************************/
static NSK2HDI_STATUS PrepareLoadKeyCommand(NDS_UBYTE *descrip_list, NDS_ULONG descrip_length, NDS_UBYTE *input_data,
                                            NDS_ULONG *data_len,     NDS_ULONG *command)
{

    const RS_MAXIMUM_COMMAND_LENGTH = 16*5+4; /* encrypted key with 4 bytes for key index and padding to multiple of 4 */
	NDS_UBYTE      *descriptor;
	NDS_ULONG      current_desc_len = 0;
    NDS_ULONG      new_desc_offset = 0;
    NDS_ULONG      scheme = 0;
	NSK2HDI_STATUS status = NSK2HDI_STATUS_FAILED;

    memset(input_data,0,RS_MAXIMUM_COMMAND_LENGTH);
	status = GetNextDescriptor(descrip_list,      descrip_length, 0, HDX_ENCRYPTION_SCHEME_DSCR_TAG, &descriptor, 
		                       &current_desc_len, &new_desc_offset);
    
    if(NSK2HDI_STATUS_OK == status)
    {
        scheme = (NDS_ULONG)(((NDS_ULONG) descriptor[2] << 8) + (NDS_ULONG) descriptor[3]);

   		switch(scheme) 
		{
			
		case DES_2KEY_DED:
			(*command)  = VGK_TDES_LOAD_ESA_CW;
			break;
			
		case AES_128_WITH_128_CW:
			(*command) = VGK_AES_LOAD_ESA_CW;
			break;
			
		default:
			NSK2HDI_DEBUG_PRINT("PrepareLoadKeyCommand:: no such scheme %d\n", scheme);
			return NSK2HDI_STATUS_FAILED;
		}/*switch*/

		NSK2HDI_DEBUG_PRINT("PrepareLoadKeyCommand:: scheme descriptor was found. scheme = [%d]\n",scheme);

        /* get the ecnrypted CW */
    	status = GetNextDescriptor(descrip_list,      descrip_length, 0, HDX_ENCRYPTED_CW_DSCR_TAG, &descriptor, 
	    	                       &current_desc_len, &new_desc_offset);
        if (NSK2HDI_STATUS_OK == status)
        {
            memcpy(input_data+1+16*4,descriptor+2,current_desc_len);
        }
        else
        {
            NSK2HDI_DEBUG_PRINT("PrepareLoadKeyCommand:: scheme, but no encrypted CW\n");
            return NSK2HDI_STATUS_FAILED;
        }

        /* loop through the encrypted keys */

   		new_desc_offset = 0;

		/*
		 *  Reading the HDX_ENCRYPTED_KEY_DSCR_TAG descriptors
		 */
		while(new_desc_offset < descrip_length)
        {
            	status = GetNextDescriptor(descrip_list,      descrip_length, new_desc_offset, HDX_ENCRYPTED_KEY_DSCR_TAG, &descriptor, 
            		                       &current_desc_len, &new_desc_offset);
                NSK2HDI_DEBUG_PRINT("PrepareLoadKeyCommand: status=0x%x, new_desc_offset=%d descrip_length=%d\n",status,new_desc_offset,descrip_length);
                if (NSK2HDI_STATUS_OK != status)
                {
                    break;
                }
                NSK2HDI_DEBUG_PRINT("PrepareLoadKeyCommand: encrypted key index %d at offset %d\n",descriptor[2],new_desc_offset);
                memcpy(input_data+1+16*(4-descriptor[2]),descriptor+4,descriptor[3]);
			    new_desc_offset = new_desc_offset+current_desc_len+2;

        } /* loop over HDX_ENCRYPTED_KEY_DSCR_TAG */

        *data_len = RS_MAXIMUM_COMMAND_LENGTH;

	}/*if HDX_ENCRYPTION_SCHEME_DSCR_TAG exists*/
	else
	{
	    /*
	     *  Checking if HDX_CLEAR_CW_DESC_TAG exists
		 */
		status = GetNextDescriptor(descrip_list,      descrip_length, 0, HDX_CLEAR_CW_DESC_TAG, &descriptor, 
			                       &current_desc_len, &new_desc_offset);
		
		if(NSK2HDI_STATUS_OK != status)
		{
			NSK2HDI_DEBUG_PRINT("PrepareLoadKeyCommand:: neither HDX_CLEAR_CW_DESC_TAG exists nor HDX_ENCRYPTION_SCHEME_DSCR_TAG\n");
			return status;
		}

		NSK2HDI_DEBUG_PRINT("PrepareLoadKeyCommand:: HDX_CLEAR_CW_DESC_TAG was found\n");

		memcpy(input_data, descriptor+2, current_desc_len);
		(*command) = SET_ESA_CW;
		(*data_len) = current_desc_len;
		
	}/*else - HDX_ENCRYPTION_SCHEME_DSCR_TAG does not exist*/

    NSK2HDI_DEBUG_PRINT("PrepareLoadKeyCommand:: the prepared command is: command = [%d], data length = [%d]\n",*command, *data_len);

    return NSK2HDI_STATUS_OK;
}/*PrepareLoadKeyCommand*/

/******************************************************************************
 * Name         PrepareChallengeResponseCommand        
 *
 * Description  Prepares the parameters for the load key command. 
 *
 * In Params    descrip_list    list of the descriptors
 *              descrip_length  the length of the descriptors list
 *              nonce           
 *
 * Out Params   input_data      will be set with he keys descriptors (input for the load key execute command)            
 *              data_len        the length of data given as parameter to the command
 *              command         command opcode
 *                               
 *
 * Return value  status          NSK2HDI_STATUS_OK, NSK2HDI_STATUS_FAILED
 *
 ******************************************************************************/
static NSK2HDI_STATUS PrepareChallengeResponseCommand(NDS_UBYTE *descrip_list, NDS_ULONG descrip_length, NDS_UBYTE *nonce, NDS_UBYTE nonce_length, NDS_UBYTE *input_data,
                                            NDS_ULONG *data_len,     NDS_ULONG *command)
{

    const RS_MAXIMUM_COMMAND_LENGTH = 16*5+4; 
	NDS_UBYTE      *descriptor;
	NDS_ULONG      current_desc_len = 0;
    NDS_ULONG      new_desc_offset = 0;
    NDS_ULONG      scheme = 0;
	NSK2HDI_STATUS status = NSK2HDI_STATUS_FAILED;

    memset(input_data,0,RS_MAXIMUM_COMMAND_LENGTH);

	status = GetNextDescriptor(descrip_list,      descrip_length, 0, HDX_ENCRYPTION_SCHEME_DSCR_TAG, &descriptor, 
		                       &current_desc_len, &new_desc_offset);
    
    if(NSK2HDI_STATUS_OK == status)
    {
        scheme = (NDS_ULONG)(((NDS_ULONG) descriptor[2] << 8) + (NDS_ULONG) descriptor[3]);

		NSK2HDI_DEBUG_PRINT("PrepareChallengeResponseCommand:: scheme descriptor was found. scheme = [%d]\n",scheme);

        memcpy(input_data+1+16*3,nonce,nonce_length);

        /* loop through the encrypted keys */

   		new_desc_offset = 0;

		/*
		 *  Reading the HDX_ENCRYPTED_KEY_DSCR_TAG descriptors
		 */
		while(new_desc_offset < descrip_length)
        {
        	status = GetNextDescriptor(descrip_list,      descrip_length, new_desc_offset, HDX_ENCRYPTED_KEY_DSCR_TAG, &descriptor, 
        		                       &current_desc_len, &new_desc_offset);
            NSK2HDI_DEBUG_PRINT("PrepareChallengeResponseCommand: status=0x%x, new_desc_offset=%d descrip_length=%d\n",status,new_desc_offset,descrip_length);
            if (NSK2HDI_STATUS_OK != status)
            {
                break;
            }
            NSK2HDI_DEBUG_PRINT("PrepareChallengeResponseCommand: encrypted key index %d at offset %d\n",descriptor[2],new_desc_offset);
            memcpy(input_data+1+16*(4-descriptor[2]),descriptor+4,descriptor[3]);
		    new_desc_offset = new_desc_offset+current_desc_len+2;

        } /* loop over HDX_ENCRYPTED_KEY_DSCR_TAG */

	}/*if HDX_ENCRYPTION_SCHEME_DSCR_TAG exists*/

    switch(scheme) 
	{
		
	case DES_2KEY_DED:
		(*command)  = VGK_TDES_CHALLENGE_RESPONSE;
		break;
		
	case AES_128_WITH_128_CW:
		(*command) = VGK_AES_CHALLENGE_RESPONSE;
		break;
		
	default:
		NSK2HDI_DEBUG_PRINT("PrepareChallengeResponseCommand:: no such scheme %d\n", scheme);
		return NSK2HDI_STATUS_FAILED;
	}/*switch*/

    *data_len = RS_MAXIMUM_COMMAND_LENGTH;

    NSK2HDI_DEBUG_PRINT("PrepareChallengeResponseCommand:: the prepared command is: command = [%d], data length = [%d]\n",*command, *data_len);

    return NSK2HDI_STATUS_OK;
}

/******************************************************************************
 * Name         NSK2HDI_GetGroupInfo        
 *
 * Description   
 *
 * In Params              
 *
 * Out Params   
 *
 * Return value None 
 *
 * Comment      Temporary till the next phase 
 ******************************************************************************/
void NSK2HDI_GetGroupInfo(NDS_ULONG *g_num, NDS_UBYTE *g_info)
{
    NDS_UBYTE   temp_buf[4];

	NSK2HDI_DEBUG_PRINT("NSK2HDI_GetGroupInfo::start");
    
    *g_num = harm_group_num;
	memcpy(g_info ,(NDS_UBYTE *)groups_info,sizeof(NSK2HDI_GROUP_INFO)*harm_group_num);

}

/******************************************************************************
 * Name         NSK2HDI_GetVtable        
 *
 * Description  Setting the a pointer of the NSKM with the function pointer list 
 *
 * In Params    vtable          
 *
 * Out Params   None
 *
 * Return value None 
 *
 * Comment      Temporary till the next phase 
 ******************************************************************************/
void NSK2HDI_GetVtable(NSK2HDI_FTABLE * nskm_vtable)
{

	NSK2HDI_DEBUG_PRINT("NSK2HDI_GetVtable::start");
	memcpy(nskm_vtable,&v_table,sizeof(NSK2HDI_FTABLE));

}/*NSK2HDI_GetVtable*/


/*******************************************************************************
 *
 * Description  setting the static variable NSK2HDI_FTABLE with the NSKHDI API
 *              functions
 *
 * In Params    vtable          
 *
 * Out Params   None
 *
 * Return value None
 *
 ******************************************************************************/
static void CreateVtable(NSK2HDI_VTABLE * vtable)
{
    int i;

    NSK2HDI_DEBUG_PRINT("CreateVtable::start\n");

    for(i = 0; i < (int)vtable->num_vfunctions; i++)
    {
        switch(vtable->vfunction[i].id)
        {
        case NSK2HDI_CASOCGROUPDEVICE_OPEN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CASOCGROUPDEVICE_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.SoC_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CASOCGROUPDEVICE_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CASOCGROUPDEVICE_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.SoC_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CASOCGROUPDEVICE_ENUMERATECHILDREN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CASOCGROUPDEVICE_ENUMERATECHILDREN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.SoC_EnumerateChildren = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CASOCGROUPDEVICE_REGISTERENUMERATIONCHANGECB_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CASOCGROUPDEVICE_REGISTERENUMERATIONCHANGECB_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.SoC_RegisterEnumerationChangeCB = vtable->vfunction[i].func;
            break;

        case NSK2HDI_OTPDEVICE_OPEN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_OTPDEVICE_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Otp_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_OTPDEVICE_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_OTPDEVICE_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Otp_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_OTPDEVICE_GETPROPERTIES_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_OTPDEVICE_GETPROPERTIES_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Otp_GetProperties = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_OPEN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_NSKDEVICE_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Nsk_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_NSKDEVICE_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Nsk_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_READ8_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_NSKDEVICE_READ8_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Nsk_Read8 = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_WRITE8_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_NSKDEVICE_WRITE8_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Nsk_Write8 = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_READ32_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_NSKDEVICE_READ32_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Nsk_Read32 = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_WRITE32_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_NSKDEVICE_WRITE32_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Nsk_Write32 = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_EXECUTECMD_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_NSKDEVICE_EXECUTECMD_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Nsk_ExecuteCmd = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_REGISTEREVENTCB_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_NSKDEVICE_REGISTEREVENTCB_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Nsk_RegisterEventCB = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_ACKNOWLEDGEKTE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_NSKDEVICE_ACKNOWLEDGEKTE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Nsk_AcknowledgeKte = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_BASICINITIALIZATIONCOMPLETE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_NSKDEVICE_BASICINITIALIZATIONCOMPLETE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Nsk_BasicInitializationComplete = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELTABLEDEVICE_OPEN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELTABLEDEVICE_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CmT_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELTABLEDEVICE_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELTABLEDEVICE_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CmT_Close = vtable->vfunction[i].func;
            break;

		case NSK2HDI_CMCHANNELGROUPDEVICE_OPEN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELGROUPDEVICE_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
			v_table.CmT_GroupDeviceOpen = vtable->vfunction[i].func;
            break;

		case NSK2HDI_CMCHANNELGROUPDEVICE_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELGROUPDEVICE_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
			v_table.CmT_GroupDeviceClose = vtable->vfunction[i].func;
            break;

		case NSK2HDI_CMCHANNELGROUPDEVICE_GETPROPERTIES_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELGROUPDEVICE_GETPROPERTIES_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
			v_table.CmT_GroupDeviceGetProperties = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELTABLEDEVICE_ENUMERATECHILDREN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELTABLEDEVICE_ENUMERATECHILDREN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CmT_EnumerateChildren = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_OPEN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CAPIDPROXY_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CaPP_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CAPIDPROXY_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CaPP_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_SETPRIMARYSTREAMPID_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CAPIDPROXY_SETPRIMARYSTREAMPID_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CaPP_SetPrimaryStreamPID = vtable->vfunction[i].func;
            break;

		case NSK2HDI_CAPIDPROXY_SETPRIMARYSTREAMCMCHANNEL_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CAPIDPROXY_SETPRIMARYSTREAMCMCHANNEL_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CaPP_SetPrimaryStreamCmChannel = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_REMOVEPRIMARYSTREAMCMCHANNEL_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CAPIDPROXY_REMOVEPRIMARYSTREAMCMCHANNEL_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CaPP_RemovePrimaryStreamCmChannel = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_SETSECONDARYSTREAM_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CAPIDPROXY_SETSECONDARYSTREAM_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CaPP_SetSecondaryStream = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_REMOVESECONDARYSTREAM_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CAPIDPROXY_REMOVESECONDARYSTREAM_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CaPP_RemoveSecondaryStream = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_OPEN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELDEVICE_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CmC_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELDEVICE_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CmC_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_CONFIGURE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELDEVICE_CONFIGURE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CmC_Configure = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_WRITETRANSPORTKEY_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELDEVICE_WRITETRANSPORTKEY_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CmC_WriteTransportKey = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_INVALIDATEKEYS_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELDEVICE_INVALIDATEKEYS_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CmC_InvalidateKeys = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_GETCOOKIE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_CMCHANNELDEVICE_GETCOOKIE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.CmC_GetCookie = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MTABLEDEVICE_OPEN_FUNC_ID: 
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MTABLEDEVICE_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_TableDevice_Open = vtable->vfunction[i].func;
            break;
        
        case NSK2HDI_M2MTABLEDEVICE_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MTABLEDEVICE_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_TableDevice_Close = vtable->vfunction[i].func;
            break;
    
        case NSK2HDI_M2MTABLEDEVICE_ENUMERATECHILDREN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MTABLEDEVICE_ENUMERATECHILDREN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_TableDevice_EnumerateChildren = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELGROUPDEVICE_OPEN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MCHANNELGROUPDEVICE_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_ChannelGroupDevice_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELGROUPDEVICE_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MCHANNELGROUPDEVICE_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_ChannelGroupDevice_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELGROUPDEVICE_GETPROPERTIES_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MCHANNELGROUPDEVICE_GETPROPERTIES_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_ChannelGroupDevice_GetProperties = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_OPEN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MCHANNELDEVICE_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_ChannelDevice_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MCHANNELDEVICE_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_ChannelDevice_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_CONFIGURE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MCHANNELDEVICE_CONFIGURE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_ChannelDevice_Configure = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_WRITETM2MKEY_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MCHANNELDEVICE_WRITETM2MKEY_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_ChannelDevice_WriteM2MKey = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_NSKWRITETM2MKEY_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MCHANNELDEVICE_NSKWRITETM2MKEY_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_ChannelDevice_NSKWriteM2MKey = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_GETCOOKIE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_M2MCHANNELDEVICE_GETCOOKIE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.M2m_ChannelDevice_GetCookie = vtable->vfunction[i].func;
            break;
    
        case NSK2HDI_DMADEVICE_OPEN_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_DMADEVICE_OPEN_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Dma_Device_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_DMADEVICE_CLOSE_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_DMADEVICE_CLOSE_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Dma_Device_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_DMADEVICE_GETPROPERTIES_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_DMADEVICE_GETPROPERTIES_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Dma_Device_GetProperties = vtable->vfunction[i].func;
            break;

        case NSK2HDI_DMADEVICE_WRITEDATA_FUNC_ID:
            NSK2HDI_DEBUG_PRINT("set NSK2HDI_DMADEVICE_WRITEDATA_FUNC_ID 0x%08x\n", vtable->vfunction[i].func);
            v_table.Dma_Device_WriteData = vtable->vfunction[i].func;
            break;
            
        }/*switch*/
    }/*for*/

}/*CreateVtable*/




/******************************************************************************
 * Name         NSK2HDI_NOTIFY_EVENT_FN
 *
 * Description  This section defines a data type that represents a pointer to a
 *              callback function that is used by the NSK2 Manager to provide asynchronous notification of an event. 
 *
 * In Params    nsk_handle   Identifies the specific NSK2 hardware when there
 *                           is more than one NSK2 instance. If there is only
 *                           one NSK2 instance, the value of this variable will be zero      
 *              event_id     This parameter identifies the event
 *              event_param  provide data associated with the event. The meaning of
 *                           the data will depend upon the event
 *
 * Out Params   None
 *
 * Return value NSK2HDI_STATUS_OK, NSKM_EVENT_UNKNOWN
 *
 * Direction     Called by NSK Manager
 *
 * Comment       This function does not support multiple calls
 ******************************************************************************/
NSK2HDI_STATUS NSK2HDI_NOTIFY_EVENT_FN(unsigned int  nsk_handle, unsigned int  event_id, unsigned long event_param)
{
    NSK2HDI_DEBUG_PRINT("NSKM_NOTIFY_EVENT_FN:: event %d happened\n", event_id);

    return NSK2HDI_STATUS_OK;

}/*NSK2HDI_NOTIFY_EVENT_FN*/



/******************************************************************************
 * Name         NSK2HDI_CaMasterDevice_RegisterRootDevice        
 *
 * Description  Registers the child device with the Verifier 
 *
 * In Params    child_device -       Structure carrying the identification
 *                                   information about the registering device
 *              vtable       -       Pointer to the structure describing the interfaces 
 *                                   exposed by the registering device tree
 *
 * Out Params   child_device_handle  A handle assigned by the Verifier to the
 *                                   registered device
 *
 * Return value NSK2HDI_STATUS_OK, NSK2HDI_STATUS_FAILED, NSK2HDI_STATUS_INVALID_REQUEST
 *
 * Direction     Called by Driver
 *
 * Comment       This function does not support multiple calls
 ******************************************************************************/
NSK2HDI_STATUS NSK2HDI_CaMasterDevice_RegisterRootDevice (NDS_ULONG	            device_type,
														  NSK2HDI_VTABLE       *vtable, 
														  NSK2HDI_DEVICE_ID    *root_device_id,
														  NSK2HDI_HANDLE       *registration_handle)
{
    unsigned long nsk_proc;
	int ret;

	soc_device.device_type = device_type;

    /*
     *  Copy the virtual table which contains all the API functions 
     *  supported by the device
     */
    CreateVtable(vtable);

    /*
     *  Setting device handle and root device id to dummy values 
     */
	*root_device_id = NSK2HDI_ROOT_DEVICE_ID_DUMMY;
    *registration_handle = (NSK2HDI_HANDLE)1;
	soc_device.device_id = *root_device_id;

	NSK2HDI_DEBUG_PRINT("NSK2HDI_CaMasterDevice_RegisterRootDevice:: root device id = [%d], registration handle = [%d], SOC device ID = [%d]\n",
		                *root_device_id, *registration_handle, soc_device.device_id);

#ifdef NSK2_STANDALONE_TEST
#if 0 
	ret = X_NDS_OS_CreateProcess ("NSK THREAD", 
                          NSK2HDI_InitThread,
                          10,
                          0 /*NDS_OS_NSKGLUE_PROC_STACK_SIZE*/ ,
                          16 /*NDS_OS_NSKGLUE_PROC_SIG_QUEUE_SIZE*/,
                          4 /* NDS_OS_NSKGLUE_PROC_SIG_QUEUE_SIZE */,
                          &nsk_proc);
#else
	NSK2HDI_InitThread(NULL);

#endif
#else

    ret = NDS_OS_CreateProcess ("NSK THREAD", 
                          NSK2HDI_InitThread,
                          10,
                          0 /*NDS_OS_NSKGLUE_PROC_STACK_SIZE*/ ,
                          16 /*NDS_OS_NSKGLUE_PROC_SIG_QUEUE_SIZE*/,
                          4 /* NDS_OS_NSKGLUE_PROC_SIG_QUEUE_SIZE */,
                          &nsk_proc);
#endif

	NSK2HDI_DEBUG_PRINT("\nAt line %d of %s NDS_OS_CreateProcess() ret = %d \n", __LINE__,__FILE__,ret);

    return NSK2HDI_STATUS_OK;


}/*NSK2HDI_CaMasterDevice_RegisterRootDevice*/


NSK2HDI_STATUS NSK2HDI_CaMasterDevice_UnregisterRootDevice (NSK2HDI_HANDLE registration_handle)
{
    return NSK2HDI_STATUS_OK;
}



/******************************************************************************
 * Name          NSK2HDI_InitThread        
 *
 * Description   NSK THREAD, task main function  
 *
 * In Params     (int)dummy = index into EmmThreadData[]
 *
 * Out Params    None
 *
 * Return value  NULL
 ******************************************************************************/
static void NSK2HDI_InitThread(void *dummy)
{
    NSK2HDI_HANDLE           CaSoCGroup_handle;
    NSK2HDI_CHILD_DEVICE     soc_child_device[NSK2HDI_MAX_SOC_CHILD_DEVICE_NUM];/*TBD Esthy - should it be static or local is fine?*/
    NSK2HDI_HANDLE           device_handle;
	NSK2HDI_HANDLE	         CmChannelGroup_handle;
    NSK2HDI_HANDLE	         M2MChannelGroup_handle;
    NSK2HDI_CHILD_DEVICE     groups[NSK2HDI_MAX_GROUPS_NUM];
    NSK2HDI_CHILD_DEVICE     m2m_groups[NSK2HDI_MAX_GROUPS_NUM];
    NDS_ULONG                group_num = 0;
    NDS_ULONG                m2m_group_num = 0;
    NDS_ULONG                soc_actual_child_device_num = 0, i, j, k, x;
    NDS_ULONG                nsk_manager_version = 0;
    NSK2HDI_STATUS           status;
    
    /*
     *  Init xConnection data structure   
     */
    memset(connection_info, 0, MAX_XCONNECTIONS*sizeof(CONNECTION_INFO));

    for(i = 0; i < MAX_XCONNECTIONS; i++)
    {
        connection_info[i].x_connection = HD_INVALID_CONNECTION;
		connection_info[i].ca_value =1;
		
    }


    status = v_table.SoC_Open(soc_device.device_id, &CaSoCGroup_handle);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in SoC_Open\n");
        return;
    }

    /*
     *  In the first time we first query for the number of connected devices
     */
    status = v_table.SoC_EnumerateChildren(CaSoCGroup_handle, &soc_actual_child_device_num, NULL);
    
    if((status != NSK2HDI_STATUS_OK) || (soc_actual_child_device_num > NSK2HDI_MAX_SOC_CHILD_DEVICE_NUM))
    {
        if(soc_actual_child_device_num > NSK2HDI_MAX_SOC_CHILD_DEVICE_NUM)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in SoC_EnumerateChildren num of child device is %d is greater than maximum %d\n",
                   soc_actual_child_device_num, NSK2HDI_MAX_SOC_CHILD_DEVICE_NUM);
        }
        else
        {
            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in SoC_EnumerateChildren 1st call\n");
        }
        /*
         *  Closing the opened devices
         */
        v_table.SoC_Close(CaSoCGroup_handle);
        return;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: SoC_EnumerateChildren 1st call - the number of child device is: %d\n", soc_actual_child_device_num);


    status = v_table.SoC_EnumerateChildren(CaSoCGroup_handle, &soc_actual_child_device_num,  soc_child_device);


    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in SoC_EnumerateChildren 2nd call\n");
        /*
         *  Closing the opened devices
         */
        v_table.SoC_Close(CaSoCGroup_handle);
        return;
    }

    NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: SoC_EnumerateChildren 2nd call - the number of child device is: %d\n", soc_actual_child_device_num);

    /*
     *  Going through each device and handling it according to its type
     */
    for(i = 0; i < soc_actual_child_device_num; i++)
    {
       device_handle = NSK2HDI_ILLEGAL_HANDLE;

	   NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: scanning device i=[%d] the device type is: %d\n", i,soc_child_device[i].device_type);


        switch(soc_child_device[i].device_type)
        {
        case NSK2HDI_NSK_DEVICE_TYPE:
            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: NSK2HDI_NSK_DEVICE_TYPE case\n");
            nskm_device_id = soc_child_device[i].device_id;
            break;

        case NSK2HDI_CMCHANNEL_TABLE_DEVICE_TYPE:

            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: NSK2HDI_CMCHANNEL_TABLE_DEVICE_TYPE case\n");

                status = v_table.CmT_Open(soc_child_device[i].device_id, &device_handle);

                if(status != NSK2HDI_STATUS_OK)
                {
                    NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in CmT_Open of device id = %d\n", soc_child_device[i].device_id);
                    break;
                }

                cmt_device_handle = device_handle;

				NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: CmT_Open succeeded\n");

                /*
                 *  In the first time we first query for the number groups
                 */
				status = v_table.CmT_EnumerateChildren(device_handle,
													   &group_num,
													   NULL);

                if((status != NSK2HDI_STATUS_OK) || (group_num > NSK2HDI_MAX_GROUPS_NUM))
                {
                    NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in CmT_EnumerateChildren 1st call the group num = %d\n",group_num);
                    break;
                }

				NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: CmT_EnumerateChildren 1st call succeeded the group num = %d\n",group_num);


				status = v_table.CmT_EnumerateChildren(device_handle,
					                                   &group_num,
					                                   groups);

				if(status != NSK2HDI_STATUS_OK)
                {
                    NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in CmT_EnumerateChildren 2nd call\n");
                    break;
                }

                harm_group_num = group_num;

				NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: CmT_EnumerateChildren 2nd call succeeded the group num = %d\n",group_num);

                /*
				 *  Opening each group device
				 */
                for(j = 0; j < group_num; j++)
                {
                    memcpy(&(groups_info[j].group), &groups[j], sizeof(NSK2HDI_CHILD_DEVICE));

					status = v_table.CmT_GroupDeviceOpen(groups_info[j].group.device_id, &CmChannelGroup_handle);

					if(status != NSK2HDI_STATUS_OK)
					{
						NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in CmT_GroupDeviceOpen of group %d\n", groups_info[j].group.device_id);
						break;
					}

					NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: succeeded in CmT_GroupDeviceOpen of group %d\n", groups_info[j].group.device_id);

					
					/*
					 *  In the first time we first query for the size of the descriptor list
					 */
					status = v_table.CmT_GroupDeviceGetProperties(CmChannelGroup_handle,
						                                          NSK2HDI_CMCHANNELGROUP_READ_ALL_DESCRIPTORS_REQUEST,
													              &groups_info[j].desc_size,
													              NULL);

					if(status != NSK2HDI_STATUS_OK)
					{
						NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in CmT_GroupDeviceGetProperties 1st call\n");
						v_table.CmT_GroupDeviceClose(CmChannelGroup_handle);

						break;
					}

					NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: succeeded in CmT_GroupDeviceGetProperties 1st call desc size = %d\n",groups_info[j].desc_size);

					status = v_table.CmT_GroupDeviceGetProperties(CmChannelGroup_handle,
						                                          NSK2HDI_CMCHANNELGROUP_READ_ALL_DESCRIPTORS_REQUEST,
					                                              &groups_info[j].desc_size,
					                                              groups_info[j].desc_group);

					if(status != NSK2HDI_STATUS_OK)
					{
						NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in CmT_GroupDeviceGetProperties 2nd call\n");
						v_table.CmT_GroupDeviceClose(CmChannelGroup_handle);
						
						break;
					}

                    printf("\ngroups_info[%d]\n", j);
                    printf("---------------\n");
                    printf("groups_info[%d].group.device_id = 0x%02x\n", j, groups_info[j].group.device_id);
                    printf("groups_info[%d].group.device_type = 0x%02x\n", j, groups_info[j].group.device_type);
                    printf("groups_info[%d].desc_size = 0x%02x\n", j, groups_info[j].desc_size);
                    printf("\ngroups_info[%d].desc_group = \n", j);

                    for(x=0;x<groups_info[j].desc_size;x++){
		                printf("0x%02x ", groups_info[j].desc_group[x] & 0xff);
	                }
	                printf("\n");

					NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: succeeded in CmT_GroupDeviceGetProperties 2nd call\n");
                    
                }/*for*/
                            
                break;

        case NSK2HDI_OTP_DEVICE_TYPE:
            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: NSK2HDI_OTP_DEVICE_TYPE case\n");
                break;

            case NSK2HDI_M2MTABLE_DEVICE_TYPE:
				NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: NSK2HDI_M2MTABLE_DEVICE_TYPE case\n");

                status = v_table.M2m_TableDevice_Open(soc_child_device[i].device_id, &device_handle);
        
                if(status != NSK2HDI_STATUS_OK)
                {
                    NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in M2MTable_Open of device id = %d\n", soc_child_device[i].device_id);
                    break;
                }

                NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: M2m_TableDevice_Open succeeded\n");

                /*
                 *  In the first time we first query for the number m2m groups
                 */
		        status = v_table.M2m_TableDevice_EnumerateChildren(device_handle, &m2m_group_num, NULL);

                if((status != NSK2HDI_STATUS_OK) || (m2m_group_num > NSK2HDI_MAX_GROUPS_NUM))
                {
                    NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in M2m_TableDevice_EnumerateChildren 1st call the m2m group num = %d\n",m2m_group_num);
                    break;
                }

		        NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: M2m_TableDevice_EnumerateChildren 1st call succeeded the m2m group num = %d\n",m2m_group_num);

		        status = v_table.M2m_TableDevice_EnumerateChildren(device_handle, &m2m_group_num, m2m_groups);

		        if(status != NSK2HDI_STATUS_OK)
                {
                    NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in M2m_TableDevice_EnumerateChildren 2nd call\n");
                    break;
                }

		        NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: M2m_TableDevice_EnumerateChildren 2nd call succeeded the m2m group num = %d\n",m2m_group_num);

                /*
		         *  Opening each m2m group device
		         */
                for(k = 0, j = 0; j < m2m_group_num; j++)
                {
                    if(m2m_groups[j].device_type == NSK2HDI_DMA_DEVICE_TYPE)
                    {
                        DMA_DeviceID = m2m_groups[j].device_id;
                    }
                    else
                    {
                        memcpy(&(m2m_groups_info[k].group), &m2m_groups[j], sizeof(NSK2HDI_CHILD_DEVICE));

			            status = v_table.M2m_ChannelGroupDevice_Open(m2m_groups_info[k].group.device_id, &M2MChannelGroup_handle);

			            if(status != NSK2HDI_STATUS_OK)
			            {
				            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in M2m_ChannelGroupDevice_Open of group %d\n", m2m_groups_info[k].group.device_id);
				            break;
			            }

			            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: succeeded in M2m_ChannelGroupDevice_Open of group %d\n", m2m_groups_info[k].group.device_id);
            			
			            /*
			             *  In the first time we first query for the size of the descriptor list
			             */
			            status = v_table.M2m_ChannelGroupDevice_GetProperties(M2MChannelGroup_handle,
				                                                      NSK2HDI_M2MCHANNELGROUP_READ_ALL_DESCRIPTORS_REQUEST,
											                          &m2m_groups_info[k].desc_size,
											                          NULL);

			            if(status != NSK2HDI_STATUS_OK)
			            {
				            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in M2m_ChannelGroupDevice_GetProperties 1st call\n");
				            v_table.M2m_ChannelGroupDevice_Close(M2MChannelGroup_handle);

				            break;
			            }

			            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: succeeded in M2m_ChannelGroupDevice_GetProperties 1st call desc size = %d\n",m2m_groups_info[k].desc_size);

			            status = v_table.M2m_ChannelGroupDevice_GetProperties(M2MChannelGroup_handle,
				                                                      NSK2HDI_M2MCHANNELGROUP_READ_ALL_DESCRIPTORS_REQUEST,
			                                                          &m2m_groups_info[k].desc_size,
			                                                          m2m_groups_info[k].desc_group);

			            if(status != NSK2HDI_STATUS_OK)
			            {
				            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in M2m_ChannelGroupDevice_GetProperties 2nd call\n");
				            v_table.M2m_ChannelGroupDevice_Close(M2MChannelGroup_handle);
            				
				            break;
			            }

			            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: succeeded in M2m_ChannelGroupDevice_GetProperties 2nd call\n");

                        printf("\m2m_groups_info[%d]\n", k);
                        printf("---------------\n");
                        printf("m2m_groups_info[%d].group.device_id = 0x%02x\n", k, m2m_groups_info[k].group.device_id);
                        printf("m2m_groups_info[%d].group.device_type = 0x%02x\n", k, m2m_groups_info[k].group.device_type);
                        printf("m2m_groups_info[%d].desc_size = 0x%02x\n", k, m2m_groups_info[k].desc_size);
                        printf("\nm2m_groups_info[%d].desc_group = \n", k);

                        for(x=0;x<m2m_groups_info[k].desc_size;x++){
		                    printf("0x%02x ", m2m_groups_info[k].desc_group[x] & 0xff);
	                    }
	                    printf("\n");

                        k++;
                    }
                    
                }/*for*/

                break;

        }/*switch*/

        if(device_handle == NSK2HDI_ILLEGAL_HANDLE)
        {
			NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: illegal device handle\n");

            if(soc_child_device[i].device_type == NSK2HDI_CMCHANNEL_TABLE_DEVICE_TYPE)
            {
                v_table.CmT_Close(device_handle);
            }
        }

        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in init process of device type %d\n",soc_child_device[i].device_type);
            /*
             *  Closing the opened devices
             */
            v_table.SoC_Close(CaSoCGroup_handle); 
            return;
        }

    }/*for - each SOC child device*/


    /*
    *  Initializing the NSK manager
    */
    status = (NSK2HDI_STATUS)NSKM_InitNskManager(NSK2HDI_NOTIFY_EVENT_FN, NULL, NULL, &nsk_manager_version);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in NSKM_InitNskManager\n");
        /*
         *  Closing the opened devices
         */
        v_table.SoC_Close(CaSoCGroup_handle);
        return;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: NSKM_InitNskManager succeeded\n");

            
    NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: NSKM_InitNskHardware nskm_device_id = 0x%x\n", nskm_device_id);

    status = (NSK2HDI_STATUS)NSKM_InitNskHardware (nskm_device_id);
    
    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: failed in NSKM_InitNskHardware\n");
    }
    else
    {
        NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: NSKM_InitNskHardware succeeded\n");
    }

    v_table.SoC_Close(CaSoCGroup_handle);
    NSK2HDI_DEBUG_PRINT("NSK2HDI_InitThread:: Thread exiting\n");

} /* NSK2HDI_InitThread (void *dummy)*/

/******************************************************************************
 * Name         HDX_ExtendedSetDescrambler        
 *
 * Description  called by the verifier to set the CW 
 *
 * In Params    x_connection             Identifier of the data stream containing 
 *                                       CA related packets
 *              stream_pid               Identifies the stream to be descrambled
 *              descrambling_key_length  The length in bytes of the parameter 
 *                                       descrambling_key_descrip 
 *              descrambling_key_descrip Pointer to the series of descriptors that
 *                                       defines the descrambling_key_descrip
 *              key                      Identifies the key of the polarity
 *
 * Out Params   None
 *
 * Return value  HD_OK, HD_INCORRECT_VALUES, HD_RESOURCE_FAIL, HD_SCHEME_NOT_SUPPORTED 
 *
 * Direction     Called by Verifier
 ******************************************************************************/
NDS_STATUS HDX_ExtendedSetDescrambler(NDS_ULONG   x_connection,
                                      NDS_USHORT  stream_pid,
                                      int         descrambling_key_length,
                                      NDS_BYTE    *descrambling_key_descrip,
                                      NDS_ODDEVEN key)
{

    NSK2HDI_HANDLE  CmChannel_handle;
    NSK2HDI_HANDLE  CaPIDProxy_handle;
    void            *cookie;
    NDS_UBYTE       scb_in;
    NDS_ULONG       xcon_index  = 0;
    NDS_ULONG       lock_handle = 0;
    NDS_ULONG       cm_index = 0;
    NDS_ULONG       merge_mode = 0;
    NDS_ULONG       command;
    NDS_ULONG       input_data_len;
    NDS_UBYTE       input_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN+4], output_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN]; /*TBD Esthy  - according to Jordan 80 is enough*/
    NDS_UBYTE       switches[12] ={0x00, 0x00, 0x00, 0x00,0x00, 0x55/*TBD Esthy - according to Reuben Sumner*/, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; /*TBD Esthy - make sure that byte 5 is correct*//* E Upper = 1, B Lower = 1, E Lower = 1*/
    NDS_UBYTE       kteMode = 0;  
    NSK2HDI_STATUS  status = STATUS_OK;
	unsigned long	reg_value;

    NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler\n");

    /*
     *  Getting the index of the specific x_connection in the xConnection data structure
     */
    status = GetXConnectionIndex(x_connection, &xcon_index);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: failed in GetXConnectionIndex\n");
        return (NDS_STATUS)status;
    }

    NSK2HDI_DEBUG_PRINT("############### GetCMChannelIndex:: xcon_index = %d, stream_pid = %d\n", xcon_index, stream_pid);
    status = GetCMChannelIndex(&connection_info[xcon_index], stream_pid, &cm_index);
    
	/*
     *  checking if channel is already allocated, if not allocating it 
     */
    if(status == NSK2HDI_STATUS_OK)
    {
		NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: channel with stream pid = %d, resides in index %d\n",stream_pid, cm_index);
        CmChannel_handle = connection_info[xcon_index].cm_channel[cm_index].CmChannelHandle;   
        CaPIDProxy_handle = connection_info[xcon_index].cm_channel[cm_index].CaPIDProxyHandle;
    }
    else
	{
        status = AllocateCMChannelIndex(&connection_info[xcon_index], &cm_index);
        if(status != NSK2HDI_STATUS_OK)
        {    
			NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: failed in GetCMChannelIndex\n");
			return (NDS_STATUS)status;
		}

		NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: allocated new channel with stream pid = %d, resides in index %d\n",stream_pid, cm_index);
    
        status = v_table.CmC_Open(groups_info[0].group.device_id/*TBD Esthy - I chose first channel entry in group 0 table*/, &CmChannel_handle);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CmC_Open failed\n");
            RemoveCMChannel(xcon_index, cm_index);

            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CmC_Open of group id [%d] succeeded\n", groups_info[0].group.device_id);
        
        /*
         *  Please note that desc_algo_type is set in function HDX_DefineDescramblerType
         *  which should be previously called by the Verifier (it has default) 
         */
        status = v_table.CmC_Configure(CmChannel_handle, 0, NULL, connection_info[xcon_index].esa_desc_size, connection_info[xcon_index].esa_desc, 0, NULL);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CmC_Configure failed\n");

            /*
             *  Closing the opened devices
             */
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);
            
            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CmC_Configure succeeded\n");
        
        status = v_table.CmC_GetCookie(CmChannel_handle, &cookie);
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CmC_GetCookie failed\n");
            /*
            *  Closing the opened devices
            */
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);
            return (NDS_STATUS)status;
        }
        NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CmC_GetCookie succeeded - cookie 0x%x\n", cookie);
        /*
         *  Setting the allocated channel into the connection_info data structure
         */
        connection_info[xcon_index].cm_channel[cm_index].CmChannelHandle = CmChannel_handle;
        connection_info[xcon_index].cm_channel[cm_index].pid = stream_pid;
        connection_info[xcon_index].cm_channel[cm_index].cookie = cookie;
        
        status = v_table.CaPP_Open(x_connection, &CaPIDProxy_handle);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CaPP_Open failed\n");
            /*
             *  Closing the opened devices
             */
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);
            
            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CaPP_Open succeeded, CaPIDProxy_handle = 0x%04x\n", CaPIDProxy_handle);
        
        /*
         *  Setting the CaPIDProxyHandle in the xConnection data structure 
         */
        connection_info[xcon_index].cm_channel[cm_index].CaPIDProxyHandle = CaPIDProxy_handle;
        
        status = v_table.CaPP_SetPrimaryStreamPID(CaPIDProxy_handle, stream_pid);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CaPP_SetPrimaryStreamPID failed stream PID = %d\n", stream_pid);
            /*
            *  Closing the opened devices
            */
            v_table.CaPP_Close(CaPIDProxy_handle);
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);
            
            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CaPP_SetPrimaryStreamPID succeeded stream PID = %d\n", stream_pid);

		status = v_table.CaPP_SetPrimaryStreamCmChannel(CaPIDProxy_handle, cookie);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CaPP_SetPrimaryStreamCmChannel failed\n");
            /*
            *  Closing the opened devices
            */
            v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
            v_table.CaPP_Close(CaPIDProxy_handle);
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);
            
            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CaPP_SetPrimaryStreamCmChannel succeeded\n");


    }/*if GetCMChannelIndex succeeded */


    status = NSKM_Lock (nskm_device_id, 
        NSKM_ACCESS_HIGHEST_PRIORITY,
        NSKM_DEFAULT_ACCESS_TIMEOUT,
        NotifyAccessTimeout,
        &lock_handle);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: NSKM_Lock failed\n");
        /*
         *  Closing the opened devices
         */
            v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
            v_table.CaPP_Close(CaPIDProxy_handle);
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);

       return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: NSKM_Lock succeeded\n");

    /*
     *  Preparing the parameters for the execute command load key
     */
	status = PrepareLoadKeyCommand(descrambling_key_descrip, descrambling_key_length, input_data, &input_data_len, &command);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: PrepareLoadKeyCommand failed\n");
        /*
         *  Closing the opened devices
         */
            v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
            v_table.CaPP_Close(CaPIDProxy_handle);
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);
    }

    NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: Calling NSKM_ExecuteCommand for loading the key with command %d\n", command);

    /*
     *  Loading the appropriate key
     */
/* memcpy(input_data+8,input_data,8);*/
    status = NSKM_ExecuteCommand(lock_handle, command, DEFAULT_CONTROL_BLOCK, input_data_len, 
                                 input_data,  0, output_data);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: loadkte failed - status 0x%x\n", status);
        
            v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
            v_table.CaPP_Close(CaPIDProxy_handle);
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);

        status = NSKM_Unlock(lock_handle);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: loadkte command [%d] succeeded\n", command);

    /*
     *  Setting the in the switches bytes 7 BITS 7-4 ESA Select BITS 3-1 ESA Sub-select BIT  0   0
     *  and 8 (Permutation and DVBCSA_var)
     *  Byte 5 is set during switches initialization
     */
    switches[7] = (NDS_UBYTE)(connection_info[xcon_index].esa_select<<4) | (connection_info[xcon_index].esa_subselect<<1);
    switches[8] = (NDS_UBYTE)(connection_info[xcon_index].ca_value); 

    /*
     *  Preparing the input_data for the execute command
     */
    input_data[0x0000] = kteMode;
    memcpy(&input_data[0x0001], connection_info[xcon_index].ExtendedVarId, 3);
    memcpy(&input_data[0x0004], switches, 12);

    /*
     *  FORCE_KTE
     */
    status = NSKM_ExecuteCommand(lock_handle, FORCE_KTE, DEFAULT_CONTROL_BLOCK, 16/*TBD Esthy*/, input_data, 8/*TBD Esthy*/, output_data);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: forcekte failed - status 0x%x\n", status);
        /*
         *  Closing the opened devices
         */
            v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
            v_table.CaPP_Close(CaPIDProxy_handle);
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);

        status = NSKM_Unlock(lock_handle);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: FORCE_KTE succeeded\n");

    if(key == ODD)
    {
        scb_in = NSK2HDI_CMCHANNEL_ODD_PARITY;
    }
    else
    {
        scb_in = NSK2HDI_CMCHANNEL_EVEN_PARITY;
    }

    status = v_table.CmC_WriteTransportKey(CmChannel_handle, 1, &scb_in, &scb_in, 0, NULL, 0, NULL, 0, NULL);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CmC_WriteTransportKey failed\n");
        /*
         *  Closing the opened devices
         */
            v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
            v_table.CaPP_Close(CaPIDProxy_handle);
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);

        status = NSKM_Unlock(lock_handle);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CmC_WriteTransportKey succeeded - scb_in [%d], scb_out [%d]\n",scb_in, scb_in);

    /*
     *  Unlock NSK Manager
     */
    status = NSKM_Unlock(lock_handle);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: NSKM_Unlock failed\n");
        /*
         *  Closing the opened devices
         */
            v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
            v_table.CaPP_Close(CaPIDProxy_handle);
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: NSKM_Unlock succeeded\n");

    return (NDS_STATUS)status;

}/*HDX_ExtendedSetDescrambler*/



/******************************************************************************
 * Name         HDX_StopDescrambler        
 *
 * Description  stop the descrambler: InvalidateKeys channel, Removing CA proxy PrimaryStream,
 *              closing ca proxy, closing channel
 *
 * In Params    x_connection       Identifier of the data stream containing CA 
 *                                 related packets
 *              descrambler_type   The descramble algorithm
 *
 * Out Params   None
 *
 * Return value  HD_OK, HD_RESOURCE_FAIL 
 *
 * Direction     Called by Verifier
 ******************************************************************************/
 NDS_STATUS HDX_StopDescrambler(NDS_ULONG x_connection, NDS_USHORT stream_pid)
 {
     
     NSK2HDI_STATUS status     = NSK2HDI_STATUS_OK;
     NDS_ULONG      xcon_index = 0;
     NDS_ULONG      cm_index = 0;
     

     /*
      *  Getting the connection_info
      */
     status = GetXConnectionIndex(x_connection, &xcon_index);

     if(status != NSK2HDI_STATUS_OK)
     {
         NSK2HDI_DEBUG_PRINT("HDX_StopDescrambler:: x_connection is not valid\n");
         return (NDS_STATUS)status;
     }

     /*
      *  Getting the CM channel index
      */
     status = GetCMChannelIndex(&connection_info[xcon_index], stream_pid, &cm_index);

     if(status != NSK2HDI_STATUS_OK)
     {
         NSK2HDI_DEBUG_PRINT("HDX_StopDescrambler:: failed in GetCMChannelIndex\n");
         return (NDS_STATUS)status;
     }

     status = v_table.CmC_InvalidateKeys(connection_info[xcon_index].cm_channel[cm_index].CmChannelHandle);

     if(status != NSK2HDI_STATUS_OK)
     {
         NSK2HDI_DEBUG_PRINT("HDX_StopDescrambler:: CmC_InvalidateKeys failed\n");
     }

     status = v_table.CaPP_RemovePrimaryStreamCmChannel(connection_info[xcon_index].cm_channel[cm_index].CaPIDProxyHandle);

     if(status != NSK2HDI_STATUS_OK)
     {
         NSK2HDI_DEBUG_PRINT("HDX_StopDescrambler:: CaPP_RemovePrimaryStream failed\n");
     }

     status = v_table.CaPP_Close((connection_info[xcon_index].cm_channel[cm_index].CaPIDProxyHandle));

     if(status != NSK2HDI_STATUS_OK)
     {
         NSK2HDI_DEBUG_PRINT("HDX_StopDescrambler:: CaPP_Close failed\n");
     }

     status = v_table.CmC_Close(connection_info[xcon_index].cm_channel[cm_index].CmChannelHandle);
     
     if(status != NSK2HDI_STATUS_OK)
     {
         NSK2HDI_DEBUG_PRINT("HDX_StopDescrambler:: CmC_Close failed\n");
     }

     RemoveCMChannel(xcon_index, cm_index);

     return (NDS_STATUS) status;
     
 }/*HDX_StopDescrambler*/




/******************************************************************************
 * Name         HDX_DefineDescramblerType        
 *
 * Description  Defines the descrambler algorithm to the driver 
 *
 * In Params    x_connection       Identifier of the data stream containing CA 
 *                                 related packets
 *              descrambler_type   The descramble algorithm
 *
 * Out Params   None
 *
 * Return value  HD_OK, HD_INCORRECT_VALUES, HD_RESOURCE_FAIL 
 *
 * Direction     Called by Verifier
 ******************************************************************************/
NDS_STATUS HDX_DefineDescramblerType(NDS_ULONG x_connection, NDS_BYTE descrambler_type)
{

    NDS_STATUS    status = HD_OK;
    NDS_ULONG       index  = 0;
    NSK2HDI_STATUS  stat;
    
    stat = GetXConnectionIndex(x_connection, &index);
    connection_info[index].descrambler_type = descrambler_type;

    /*
     *  If x_connection was found 
     */
    if((NDS_STATUS)status == HD_OK)
    {       
        switch(descrambler_type) {

        case HD_DVB_CSA_2:
            BDBG_MSG(("descrambler_type %d - HD_DVB_CSA_2\n", HD_DVB_CSA_2));
            connection_info[index].esa_select    = 1;
            connection_info[index].esa_subselect = 0;
            connection_info[index].esaSelection  = NSK2HDI_SPROFILE_DVB_CSA2; 

            connection_info[index].esa_desc_size = 6;
            connection_info[index].esa_desc[0] = NSK2HDI_CMCHANNEL_ALGORITHM_DESC_TAG;
            connection_info[index].esa_desc[1] = 1;
            connection_info[index].esa_desc[2] = NSK2HDI_SPROFILE_DVB_CSA2;
            connection_info[index].esa_desc[3] = NSK2HDI_CMCHANNEL_IV_SIGNALING_DESC_TAG;
            connection_info[index].esa_desc[4] = 1;
            connection_info[index].esa_desc[5] = NSK2HDI_CMCHANNEL_IV_NOT_SET_MODE;
            break;
        case HD_NSA:
            BDBG_MSG(("descrambler_type %d - HD_NSA\n", HD_NSA));
            connection_info[index].esa_select    = 0;
            connection_info[index].esa_subselect = 0;
            connection_info[index].esaSelection  = NSK2HDI_SPROFILE_CPCM_LSA_MDI_CBC; 

            connection_info[index].esa_desc_size = 6;
            connection_info[index].esa_desc[0] = NSK2HDI_CMCHANNEL_ALGORITHM_DESC_TAG;
            connection_info[index].esa_desc[1] = 1;
            connection_info[index].esa_desc[2] = NSK2HDI_SPROFILE_CPCM_LSA_MDI_CBC;
            connection_info[index].esa_desc[3] = NSK2HDI_CMCHANNEL_IV_SIGNALING_DESC_TAG;
            connection_info[index].esa_desc[4] = 1;
            connection_info[index].esa_desc[5] = NSK2HDI_CMCHANNEL_IV_NOT_SET_MODE;
            break;
        case HD_DES:
            BDBG_MSG(("descrambler_type %d - HD_DES\n", HD_DES));
            connection_info[index].esa_select    = 2;
            connection_info[index].esa_subselect = 0;
            connection_info[index].esaSelection  = NSK2HDI_SPROFILE_SCTE41_DES; 

            connection_info[index].esa_desc_size = 6;
            connection_info[index].esa_desc[0] = NSK2HDI_CMCHANNEL_ALGORITHM_DESC_TAG;
            connection_info[index].esa_desc[1] = 1;
            connection_info[index].esa_desc[2] = NSK2HDI_SPROFILE_SCTE52_DES;
            connection_info[index].esa_desc[3] = NSK2HDI_CMCHANNEL_IV_SIGNALING_DESC_TAG;
            connection_info[index].esa_desc[4] = 1;
            connection_info[index].esa_desc[5] = NSK2HDI_CMCHANNEL_IV_NOT_SET_MODE;
            break;
        case HD_SYN_AES:
            BDBG_MSG(("descrambler_type %d - HD_SYN_AES\n", HD_SYN_AES));
            connection_info[index].esa_select    = 0;
            connection_info[index].esa_subselect = 1;
            connection_info[index].esaSelection  = NSK2HDI_SPROFILE_SYNAMEDIA_AES; 

            connection_info[index].esa_desc_size = 6;
            connection_info[index].esa_desc[0] = NSK2HDI_CMCHANNEL_ALGORITHM_DESC_TAG;
            connection_info[index].esa_desc[1] = 1;
            connection_info[index].esa_desc[2] = NSK2HDI_SPROFILE_SYNAMEDIA_AES;
            connection_info[index].esa_desc[3] = NSK2HDI_CMCHANNEL_IV_SIGNALING_DESC_TAG;
            connection_info[index].esa_desc[4] = 1;
            connection_info[index].esa_desc[5] = NSK2HDI_CMCHANNEL_IV_NOT_SET_MODE;
            break;
        case HD_DVB_CSA_CONFORMANCE:
            BDBG_MSG(("descrambler_type %d - HD_DVB_CSA_CONFORMANCE\n", HD_DVB_CSA_CONFORMANCE));
            connection_info[index].esa_select    = 5;
            connection_info[index].esa_subselect = 0;
            connection_info[index].esaSelection  = NSK2HDI_SPROFILE_DVB_CSA_CONFORMANCE; 

            connection_info[index].esa_desc_size = 6;
            connection_info[index].esa_desc[0] = NSK2HDI_CMCHANNEL_ALGORITHM_DESC_TAG;
            connection_info[index].esa_desc[1] = 1;
            connection_info[index].esa_desc[2] = NSK2HDI_SPROFILE_DVB_CSA_CONFORMANCE;
            connection_info[index].esa_desc[3] = NSK2HDI_CMCHANNEL_IV_SIGNALING_DESC_TAG;
            connection_info[index].esa_desc[4] = 1;
            connection_info[index].esa_desc[5] = NSK2HDI_CMCHANNEL_IV_NOT_SET_MODE;
            break;
        case HD_DVB_CSA_3:
           BDBG_MSG(("descrambler_type %d - HD_DVB_CSA_3\n", HD_DVB_CSA_3));
            connection_info[index].esa_select    = 6;
            connection_info[index].esa_subselect = 0;
            connection_info[index].esaSelection  = NSK2HDI_SPROFILE_DVB_CSA3; 

            connection_info[index].esa_desc_size = 6;
            connection_info[index].esa_desc[0] = NSK2HDI_CMCHANNEL_ALGORITHM_DESC_TAG;
            connection_info[index].esa_desc[1] = 1;
            connection_info[index].esa_desc[2] = NSK2HDI_SPROFILE_DVB_CSA3;
            connection_info[index].esa_desc[3] = NSK2HDI_CMCHANNEL_IV_SIGNALING_DESC_TAG;
            connection_info[index].esa_desc[4] = 1;
            connection_info[index].esa_desc[5] = NSK2HDI_CMCHANNEL_IV_NOT_SET_MODE;

            break;
        case HD_AV_AES:
            BDBG_MSG(("descrambler_type %d - HD_AV_AES\n", HD_AV_AES));
            connection_info[index].esa_select    = 0;
            connection_info[index].esa_subselect = 2;
            connection_info[index].esaSelection  = (NDS_ULONG)DIRECTV_A3_AES; 

            break;
            
        default:
            BDBG_MSG(("descrambler_type default - use HD_DVB_CSA_2\n"));
            connection_info[index].esa_select    = 1;
            connection_info[index].esa_subselect = 0;
            connection_info[index].esaSelection  = NSK2HDI_SPROFILE_DVB_CSA2; 
   

            connection_info[index].esa_desc_size = 6;
            connection_info[index].esa_desc[0] = NSK2HDI_CMCHANNEL_ALGORITHM_DESC_TAG;
            connection_info[index].esa_desc[1] = 1;
            connection_info[index].esa_desc[2] = NSK2HDI_SPROFILE_DVB_CSA2;
            connection_info[index].esa_desc[3] = NSK2HDI_CMCHANNEL_IV_SIGNALING_DESC_TAG;
            connection_info[index].esa_desc[4] = 1;
            connection_info[index].esa_desc[5] = NSK2HDI_CMCHANNEL_IV_NOT_SET_MODE;
            break;

			
        }/*switch*/
        
    }/*if*/
    else
    {
        status = HD_RESOURCE_FAIL;
        NSK2HDI_DEBUG_PRINT("HDX_DefineDescramblerType - connection_info is full\n");

    }/*else - connection_info is full*/
    
    return status;

}/*HDX_DefineDescramblerType*/






/******************************************************************************
 * Name         HDX_SetCaValue        
 *
 * Description  Gets the descriptor scheme 
 *
 * In Params    x_connection  Identifier of the data stream containing CA 
 *                            related packets
 *              ca_value           
 *
 * Out Params   None
 *
 * Return value  HD_OK, HD_RESOURCE_FAIL 
 *
 * Direction     Called by Verifier
 ******************************************************************************/
NDS_STATUS HDX_SetCaValue(unsigned long x_connection, NDS_BYTE ca_value)
{
    int index = 0;
    NDS_STATUS status = STATUS_OK;
    
    status = (NDS_STATUS)GetXConnectionIndex(x_connection, &index);


    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_SetCaValue:: failed in GetXConnectionIndex \n");
        return status;
    }

    connection_info[index].ca_value = ca_value;

    connection_info[index].ExtendedVarId[1] = 0;
    connection_info[index].ExtendedVarId[2] = 0;

  
    switch(connection_info[index].descrambler_type) 
    {
        
    case HD_DVB_CSA_2:
    case HD_DVB_CSA_CONFORMANCE:

        connection_info[index].ExtendedVarId[0] = 0;

        break;
    case HD_NSA:
    case HD_SYN_AES:
    case HD_AV_AES:

		connection_info[index].ExtendedVarId[0] = 0;
/*        
        if(ca_value == 0)
            connection_info[index].ExtendedVarId[0] = 0;
        else if(ca_value == 1)
            connection_info[index].ExtendedVarId[0] = 0x02;
        else if(ca_value == 2)
            connection_info[index].ExtendedVarId[0] = 0x03;
*/        
        break;
        
    default:
        break;
    }

    return status;

}/*HDX_SetCaValue*/

/***************************************************************************
* Function name		: HDX_GetResponseToChallenge
* Description	    : 
* Return type		: unsigned short 
* Argument			: unsigned char * nonce
* Argument			: unsigned char nonce_length
* Argument			: int descrambling_key_length
* Argument			: unsigned char *descrambling_key_descrip
* Argument			: unsigned char * response
* Argument			: unsigned char * response_length
***************************************************************************/
unsigned short HDX_GetResponseToChallenge(unsigned char *nonce, unsigned char nonce_length, int descrambling_key_length, unsigned char *descrambling_key_descrip, unsigned char *response , unsigned char *response_length)
{
	NDS_STATUS      status = NSK2HDI_STATUS_OK;
    NDS_ULONG       lock_handle = 0;
    NDS_ULONG       command;
    NDS_ULONG       input_data_len;
    NDS_UBYTE       input_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN+4], output_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN];

    status = NSKM_Lock (nskm_device_id, 
        NSKM_ACCESS_HIGHEST_PRIORITY,
        NSKM_DEFAULT_ACCESS_TIMEOUT,
        NotifyAccessTimeout,
        &lock_handle);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_GetResponseToChallenge:: NSKM_Lock failed\n");
        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("HDX_GetResponseToChallenge:: NSKM_Lock succeeded\n");

    /*
     *  Preparing the parameters for the execute command challenge response
     */
	status = PrepareChallengeResponseCommand(descrambling_key_descrip, descrambling_key_length, nonce, nonce_length, input_data, &input_data_len, &command);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_GetResponseToChallenge:: PrepareChallengeResponseCommand failed\n");
    }

    NSK2HDI_DEBUG_PRINT("HDX_GetResponseToChallenge:: Calling NSKM_ExecuteCommand for loading the key with command %d\n", command);

    /*
     *  Loading the appropriate key
     */
    status = NSKM_ExecuteCommand(lock_handle, command, DEFAULT_CONTROL_BLOCK, input_data_len, 
                                 input_data, 24, output_data);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_GetResponseToChallenge:: execute command 0x%x failed - status 0x%x\n", command, status);
        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("HDX_GetResponseToChallenge:: execute command [%d] succeeded\n", command);
    
    status = NSKM_Unlock(lock_handle);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("HDX_GetResponseToChallenge:: NSKM_Unlock failed\n");
        return (NDS_STATUS)status;
    }

    memcpy(response, &output_data[8], 16);
    *response_length = 16;

	return status;
}


/***************************************************************************
* Function name		: HDX_EncryptData
* Description	    : 
* Return type		: unsigned short 
* Argument			: unsigned int input_data_len
* Argument			: const unsigned char *input_data
* Argument			: unsigned int output_buffer_len
* Argument			: unsigned int *actual_output_len
* Argument			: unsigned char *output_buffer
***************************************************************************/
unsigned short HDX_EncryptData(unsigned int input_data_len, const unsigned char *input_data, unsigned int output_buffer_len, unsigned int *actual_output_len, unsigned char *output_buffer)
{

	int				i, cnt, mod, default_desc_length = 64;
	unsigned short	status = NSK2HDI_STATUS_OK;
	unsigned char	TmpBuf[16];
	unsigned char	default_desc[] = {
    /* Key ids = (-1,) hide first 0 levels */
    0x04,                       /* scheme descriptor tag                 */
    0x02,
    0x00, 0x10,                 /* scheme selection                      */
    0x03,                       /* encrypted key descriptor tag          */
    0x12,
    0x04,                       /* encryption key level                  */
    0x10,                       /* encrypted key length                  */
    0xF0, 0xE1, 0xD2, 0xC3,     /* <ENCRYPTED KEY=default>               */
    0xB4, 0xA5, 0x96, 0x87,
    0x78, 0x69, 0x5A, 0x4B,
    0x3C, 0x2D, 0x1E, 0x0F,     /* </ENCRYPTED KEY>                      */
    0x03,                       /* encrypted key descriptor tag          */
    0x12,
    0x03,                       /* encryption key level                  */
    0x10,                       /* encrypted key length                  */
    0xF0, 0xE1, 0xD2, 0xC3,     /* <ENCRYPTED KEY=default>               */
    0xB4, 0xA5, 0x96, 0x87,
    0x78, 0x69, 0x5A, 0x4B,
    0x3C, 0x2D, 0x1E, 0x0F,     /* </ENCRYPTED KEY>                      */
    0x03,                       /* encrypted key descriptor tag          */
    0x12,
    0x02,                       /* encryption key level                  */
    0x10,                       /* encrypted key length                  */
    0xF0, 0xE1, 0xD2, 0xC3,     /* <ENCRYPTED KEY=default>               */
    0xB4, 0xA5, 0x96, 0x87,
    0x78, 0x69, 0x5A, 0x4B,
    0x3C, 0x2D, 0x1E, 0x0F,     /* </ENCRYPTED KEY>                      */
};

	/* for each 16 bytes (from input data) call HDX_GetResponseToChallenge with the default descriptors. */

	cnt = input_data_len/16;
	mod = input_data_len%16;

	*actual_output_len = cnt*16;

	for(i=0; i<cnt; i++) 
		HDX_GetResponseToChallenge(&input_data+(i*16), 16, default_desc_length, default_desc, &output_buffer+(i*16), 16);	


	if(mod) {

		memset(TmpBuf, 0, 16);
		memcpy(TmpBuf, &input_data[i*16], mod);
		
		HDX_GetResponseToChallenge(TmpBuf, 16, default_desc_length, default_desc, &output_buffer+(i*16), 16);	

		*actual_output_len+=16;	
	}
	return status;
}

static NSK2HDI_HANDLE test_proxy_handle = 0;

NDS_STATUS NSK2HARM_SetSecondaryPid(NDS_ULONG   x_connection,
                                    NDS_USHORT  stream_pid,
                                    NDS_USHORT  secondary_pid,
                                    int         descrambling_key_length,
                                    NDS_BYTE    *descrambling_key_descrip,
                                    int         key)
{

    NSK2HDI_HANDLE  CmChannel_handle;
    NSK2HDI_HANDLE  CaPIDProxy_handle;
    void            *cookie;
    NDS_UBYTE       scb_in;
    NDS_ULONG       xcon_index  = 0;
    NDS_ULONG       lock_handle = 0;
    NDS_ULONG       cm_index = 0;
	NDS_ULONG       merge_mode = 0; /* NSK2HDI_CAPIDPROXY_MERGED_CONTINUITY_MODE */
    NDS_ULONG       command;
    NDS_ULONG       input_data_len;
    NDS_UBYTE       input_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN+4], output_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN]; 
    NDS_UBYTE       switches[12] ={0x00, 0x00, 0x00, 0x00,0x00, 0x55/*TBD Esthy - according to Reuben Sumner*/, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; /*TBD Esthy - make sure that byte 5 is correct*//* E Upper = 1, B Lower = 1, E Lower = 1*/
    NDS_UBYTE       kteMode = 0;   
    NSK2HDI_STATUS  status = STATUS_OK;

	unsigned long reg_value;

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid\n");

    /*
     *  Getting the index of the specific x_connection in the xConnection data structure
     */
    status = GetXConnectionIndex(x_connection, &xcon_index);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: failed in GetXConnectionIndex\n");
        return (NDS_STATUS)status;
    }

    status = GetCMChannelIndex(&connection_info[xcon_index], stream_pid, &cm_index);
    
    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: failed in GetCMChannelIndex\n");
		return (NDS_STATUS)status;
    }
    else
	{
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: channel with stream pid = %d\n",secondary_pid);
        
        CaPIDProxy_handle = connection_info[xcon_index].cm_channel[cm_index].CaPIDProxyHandle;
        test_proxy_handle = CaPIDProxy_handle;

        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: allocated new channel with stream pid = %d\n",secondary_pid);
    
        status = v_table.CmC_Open(groups_info[0].group.device_id, &CmChannel_handle);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: CmC_Open failed\n");          
            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: CmC_Open of group id [%d] succeeded\n", groups_info[0].group.device_id);
        
        status = v_table.CmC_Configure(CmChannel_handle, 0, NULL, connection_info[xcon_index].esa_desc_size, connection_info[xcon_index].esa_desc, 0, NULL);
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: CmC_Configure failed\n");

            v_table.CmC_Close(CmChannel_handle);
            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: CmC_Configure succeeded\n");

        status = v_table.CmC_GetCookie(CmChannel_handle, &cookie);
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: CmC_GetCookie failed\n");
            
            v_table.CmC_Close(CmChannel_handle);
            return (NDS_STATUS)status;
        }
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: CmC_GetCookie succeeded\n");

        status = v_table.CaPP_SetSecondaryStream(CaPIDProxy_handle, cookie, secondary_pid, merge_mode);

        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: CaPP_SetSecondaryStream failed\n");
            /*
            *  Closing the opened devices
            */
            v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
            v_table.CaPP_Close(CaPIDProxy_handle);
            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);
            
            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: CaPP_SetSecondaryStream succeeded\n");
                    
    }/*if GetCMChannelIndex succeeded */
        

    status = NSKM_Lock (nskm_device_id, 
                        NSKM_ACCESS_HIGHEST_PRIORITY,
                        NSKM_DEFAULT_ACCESS_TIMEOUT,
                        NotifyAccessTimeout,
                        &lock_handle);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: NSKM_Lock failed\n");
        /*
         *  Closing the opened devices
         */
        v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: NSKM_Lock succeeded\n");

    /*
     *  Preparing the parameters for the execute command load key
     */
	status = PrepareLoadKeyCommand(descrambling_key_descrip, descrambling_key_length, input_data, &input_data_len, &command);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: PrepareLoadKeyCommand failed\n");
        /*
         *  Closing the opened devices
         */
		v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

    }

    NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: Calling NSKM_ExecuteCommand for loading the key with command %d\n", command);

    /*
     *  Loading the appropriate key
     */
    status = NSKM_ExecuteCommand(lock_handle, command, DEFAULT_CONTROL_BLOCK, input_data_len, 
                                 input_data,  0, output_data);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: loadkte failed\n");
        /*
         *  Closing the opened devices
         */
		v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        status = NSKM_Unlock(lock_handle);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: loadkte command [%d] succeeded\n", command);

    /*
     *  Setting the in the switches bytes 7 BITS 7-4 ESA Select BITS 3-1 ESA Sub-select BIT  0   0
     *  and 8 (Permutation and DVBCSA_var)
     *  Byte 5 is set during switches initialization
     */
    switches[7] = (NDS_UBYTE)(connection_info[xcon_index].esa_select<<4) | (connection_info[xcon_index].esa_subselect<<1);
    switches[8] = (NDS_UBYTE)(connection_info[xcon_index].ca_value); 

    /*
     *  Preparing the input_data for the execute command
     */
    input_data[0x0000] = kteMode;
    memcpy(&input_data[0x0001], connection_info[xcon_index].ExtendedVarId, 3);
    memcpy(&input_data[0x0004], switches, 12);

    /*
     *  FORCE_KTE
     */
    status = NSKM_ExecuteCommand(lock_handle, FORCE_KTE, DEFAULT_CONTROL_BLOCK, 16/*TBD Esthy*/, input_data, 8/*TBD Esthy*/, output_data);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: forcekte failed\n");
        /*
         *  Closing the opened devices
         */
        v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        status = NSKM_Unlock(lock_handle);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: FORCE_KTE succeeded\n");

    scb_in = NSK2HDI_CMCHANNEL_CLEAR_PARITY;

/*	CmChannel_handle = connection_info[xcon_index].cm_channel[cm_index].CmChannelHandle;   */
    status = v_table.CmC_WriteTransportKey(CmChannel_handle, 1, &scb_in, &scb_in, 0, NULL, 0, NULL, 0, NULL);
    
    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: CmC_WriteTransportKey failed\n");
        /*
         *  Closing the opened devices
         */
		v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        status = NSKM_Unlock(lock_handle);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: CmC_WriteTransportKey succeeded - scb_in [%d], scb_out [%d]\n",scb_in, scb_in);

    /*
     *  Unlock NSK Manager
     */
    status = NSKM_Unlock(lock_handle);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: NSKM_Unlock failed\n");
        /*
         *  Closing the opened devices
         */
        v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryPid:: NSKM_Unlock succeeded\n");

    return (NDS_STATUS)status;

}/*NSK2HARM_SetSecondaryPid*/

NDS_STATUS NSK2HARM_RemoveSecondaryPid(void)
{
    NSK2HDI_STATUS  status = STATUS_OK;
     
    if(test_proxy_handle) {
        
    status = v_table.CaPP_RemoveSecondaryStream(test_proxy_handle);
    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_RemoveSecondaryPid:: CaPP_RemoveSecondaryStream failed\n");
    }
    }
    return (NDS_STATUS)status;

}

static int test_index = 0;

NDS_STATUS NSK2HARM_SetSecondaryCMChannel(NDS_ULONG x_connection, NDS_USHORT  stream_pid, int *First_CmChannel_handle)
{
    NSK2HDI_HANDLE  CmChannel_handle;
    NSK2HDI_HANDLE  CaPIDProxy_handle;
    void            *cookie;
    NDS_UBYTE       scb_in;
    NDS_ULONG       xcon_index  = 0;
    NDS_ULONG       lock_handle = 0;
    NDS_ULONG       cm_index = 0;
	NDS_ULONG       merge_mode = 0;
    NDS_ULONG       command;
    NDS_ULONG       input_data_len;
    NDS_UBYTE       input_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN], output_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN]; 
    NDS_UBYTE       switches[12] ={0x00, 0x00, 0x00, 0x00,0x00, 0x55, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    NDS_UBYTE       kteMode = 0;   
    NSK2HDI_STATUS  status = STATUS_OK;

	unsigned long reg_value;
	
    /*
     *  Getting the index of the specific x_connection in the xConnection data structure
     */
    status = GetXConnectionIndex(x_connection, &xcon_index);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryCMChannel:: failed in GetXConnectionIndex\n");
        return (NDS_STATUS)status;
    }

    status = GetCMChannelIndex(&connection_info[xcon_index], stream_pid, &cm_index);
    
	/*
     *  checking if channel is already allocated 
     */
    if(status == NSK2HDI_STATUS_OK)
    {
        *First_CmChannel_handle = (int)connection_info[xcon_index].cm_channel[cm_index].CmChannelHandle;   

        CaPIDProxy_handle = connection_info[xcon_index].cm_channel[cm_index].CaPIDProxyHandle;

		status = v_table.CmC_Open(groups_info[0].group.device_id, &CmChannel_handle);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryCMChannel:: CmC_Open failed\n");
            
            return (NDS_STATUS)status;
        }

	    NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryCMChannel:: CmC_Open of group id [%d] succeeded, CmChannel_handle = 0x%04x\n", groups_info[0].group.device_id, test_index, CmChannel_handle);
        
        status = v_table.CmC_Configure(CmChannel_handle, 0, NULL, connection_info[xcon_index].esa_desc_size, connection_info[xcon_index].esa_desc, 0, NULL);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryCMChannel:: CmC_Configure failed\n");

            v_table.CmC_Close(CmChannel_handle);
			RemoveCMChannel(xcon_index, cm_index);
            return (NDS_STATUS)status;
        }

	    NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryCMChannel:: CmC_Configure succeeded\n");

        connection_info[xcon_index].cm_channel[cm_index].CmChannelHandle = CmChannel_handle;
     
    }

    status = v_table.CmC_GetCookie(CmChannel_handle, &cookie);
    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryCMChannel:: CmC_GetCookie failed\n");
        
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        return (NDS_STATUS)status;
    }
    NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryCMChannel:: CmC_GetCookie succeeded\n");

	status = v_table.CaPP_SetPrimaryStreamCmChannel(CaPIDProxy_handle, cookie);
    
    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryCMChannel:: CaPP_SetPrimaryStreamCmChannel failed\n");
       
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetSecondaryCMChannel:: CaPP_SetPrimaryStreamCmChannel succeeded\n");

    return (NDS_STATUS)status;

}/*NSK2HARM_SetSecondaryCMChannel*/

static NSK2HDI_HANDLE CaPIDProxy_harm_handle;

NDS_STATUS NSK2HARM_SetPidSameChannel(NDS_ULONG   x_connection,
                                      NDS_USHORT  stream_pid,
                                      NDS_USHORT  stream_pid_2,
                                      int         descrambling_key_length,
                                      NDS_BYTE    *descrambling_key_descrip,
                                      int         key)
{

    NSK2HDI_HANDLE  CmChannel_handle;
    NSK2HDI_HANDLE  CaPIDProxy_handle;
    void            *cookie;
    NDS_UBYTE       scb_in;
    NDS_ULONG       xcon_index  = 0;
    NDS_ULONG       lock_handle = 0;
    NDS_ULONG       cm_index = 0;
    NDS_ULONG       merge_mode = 0;
    NDS_ULONG       command;
    NDS_ULONG       input_data_len;
    NDS_UBYTE       input_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN+4], output_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN]; /*TBD Esthy  - according to Jordan 80 is enough*/
    NDS_UBYTE       switches[12] ={0x00, 0x00, 0x00, 0x00,0x00, 0x55/*TBD Esthy - according to Reuben Sumner*/, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; /*TBD Esthy - make sure that byte 5 is correct*//* E Upper = 1, B Lower = 1, E Lower = 1*/
    NDS_UBYTE       kteMode = 0;  
    NSK2HDI_STATUS  status = STATUS_OK;
	unsigned long reg_value;

    /*
     *  Getting the index of the specific x_connection in the xConnection data structure
     */
    status = GetXConnectionIndex(x_connection, &xcon_index);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: failed in GetXConnectionIndex\n");
        return (NDS_STATUS)status;
    }

    status = GetCMChannelIndex(&connection_info[xcon_index], stream_pid, &cm_index);
    
    if(status == NSK2HDI_STATUS_OK)
    {

        CmChannel_handle = connection_info[xcon_index].cm_channel[cm_index].CmChannelHandle;   
  
        status = v_table.CmC_GetCookie(CmChannel_handle, &cookie);
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("HDX_ExtendedSetDescrambler:: CmC_GetCookie failed\n");
            return (NDS_STATUS)status;
        }

        status = v_table.CaPP_Open(x_connection, &CaPIDProxy_handle);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: CaPP_Open failed\n");
            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: CaPP_Open succeeded, CaPIDProxy_handle = 0x%04x\n", CaPIDProxy_handle);
        
        CaPIDProxy_harm_handle = CaPIDProxy_handle;
        
        status = v_table.CaPP_SetPrimaryStreamPID(CaPIDProxy_handle, stream_pid_2);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: CaPP_SetPrimaryStreamPID failed stream PID = %d\n", stream_pid_2);
            
            v_table.CmC_Close(CmChannel_handle);
		    RemoveCMChannel(xcon_index, cm_index);
            
            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: CaPP_SetPrimaryStreamPID succeeded stream PID = %d\n", stream_pid_2);

		status = v_table.CaPP_SetPrimaryStreamCmChannel(CaPIDProxy_handle, cookie);
        
        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: CaPP_SetPrimaryStreamCmChannel failed\n");
            
            v_table.CmC_Close(CmChannel_handle);
		    RemoveCMChannel(xcon_index, cm_index);
            
            return (NDS_STATUS)status;
        }

		NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: CaPP_SetPrimaryStreamCmChannel succeeded\n");


    }/*if GetCMChannelIndex succeeded */

    status = NSKM_Lock (nskm_device_id, 
        NSKM_ACCESS_HIGHEST_PRIORITY,
        NSKM_DEFAULT_ACCESS_TIMEOUT,
        NotifyAccessTimeout,
        &lock_handle);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: NSKM_Lock failed\n");
        
        v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: NSKM_Lock succeeded\n");

    /*
     *  Preparing the parameters for the execute command load key
     */
	status = PrepareLoadKeyCommand(descrambling_key_descrip, descrambling_key_length, input_data, &input_data_len, &command);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: PrepareLoadKeyCommand failed\n");

        v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        status = NSKM_Unlock(lock_handle);
       
        return (NDS_STATUS)status;
    }

    NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: Calling NSKM_ExecuteCommand for loading the key with command %d\n", command);

    /*
     *  Loading the appropriate key
     */
    status = NSKM_ExecuteCommand(lock_handle, command, DEFAULT_CONTROL_BLOCK, input_data_len, 
                                 input_data,  8, output_data);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: loadkte failed - status 0x%x\n", status);
        
        v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        status = NSKM_Unlock(lock_handle);
        
        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: loadkte command [%d] succeeded\n", command);

    /*
     *  Setting the in the switches bytes 7 BITS 7-4 ESA Select BITS 3-1 ESA Sub-select BIT  0   0
     *  and 8 (Permutation and DVBCSA_var)
     *  Byte 5 is set during switches initialization
     */
    switches[7] = (NDS_UBYTE)(connection_info[xcon_index].esa_select<<4) | (connection_info[xcon_index].esa_subselect<<1);
    switches[8] = (NDS_UBYTE)(connection_info[xcon_index].ca_value); 

    /*
     *  Preparing the input_data for the execute command
     */
    input_data[0x0000] = kteMode;
    memcpy(&input_data[0x0001], connection_info[xcon_index].ExtendedVarId, 3);
    memcpy(&input_data[0x0004], switches, 12);

    /*
     *  FORCE_KTE
     */
    status = NSKM_ExecuteCommand(lock_handle, FORCE_KTE, DEFAULT_CONTROL_BLOCK, 16, input_data, 8, output_data);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: forcekte failed - status 0x%x\n", status);
        
        v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        status = NSKM_Unlock(lock_handle);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: FORCE_KTE succeeded\n");

    if(key == ODD)
    {
        scb_in = NSK2HDI_CMCHANNEL_ODD_PARITY;
    }
    else
    {
        scb_in = NSK2HDI_CMCHANNEL_EVEN_PARITY;
    }

    status = v_table.CmC_WriteTransportKey(CmChannel_handle, 1, &scb_in, &scb_in, 0, NULL, 0, NULL, 0, NULL);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: CmC_WriteTransportKey failed\n");

        v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        status = NSKM_Unlock(lock_handle);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: CmC_WriteTransportKey succeeded - scb_in [%d], scb_out [%d]\n",scb_in, scb_in);

    /*
     *  Unlock NSK Manager
     */
    status = NSKM_Unlock(lock_handle);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: NSKM_Unlock failed\n");
        
        v_table.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);
        v_table.CaPP_Close(CaPIDProxy_handle);
        v_table.CmC_Close(CmChannel_handle);
		RemoveCMChannel(xcon_index, cm_index);

        return (NDS_STATUS)status;
    }

	NSK2HDI_DEBUG_PRINT("NSK2HARM_SetPidSameChannel:: NSKM_Unlock succeeded\n");

    return (NDS_STATUS)status;

}/*HDX_ExtendedSetDescrambler*/

/******************************************************************************
 * Name         HARM_GetConnectionInfo        
 *
 * Description  Setting the a pointer of the conn_info structure for harmonizer test
 *
 * In Params    conn_info          
 *
 * Out Params   None
 *
 * Return value None 
 ******************************************************************************/
CONNECTION_INFO * HARM_GetConnectionInfo(void)
{

    return connection_info;

} /*HARM_GetConnectionInfo*/

/******************************************************************************
 * Name         HARM_GetGroupsInfo        
 *
 * Description  Setting the a pointer of the groups_info structure for harmonizer test
 *
 * In Params              
 *
 * Out Params   
 *
 * Return value  
 ******************************************************************************/
NSK2HDI_GROUP_INFO * HARM_GetGroupsInfo(void)
{
 
    return groups_info;

} /*HARM_GetGroupsInfo*/

/******************************************************************************
 * Name         HARM_GetM2MGroupsInfo        
 *
 * Description  Setting the a pointer of the m2m_groups_info structure for harmonizer test
 *
 * In Params              
 *
 * Out Params   
 *
 * Return value  
 ******************************************************************************/
NSK2HDI_GROUP_INFO * HARM_GetM2MGroupsInfo(void)
{
 
    return m2m_groups_info;

} /*HARM_GetM2MGroupsInfo*/

