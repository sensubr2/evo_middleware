/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CMA
*  Task/Module Name    :    CDI GLUE
*  File Name           :    282_DESC.C
*  Author              :    Julia Rabinovich
*  Creation Date       :    13/09/2004
*  Description         :    File containing the code to receive and reply to
*                      :    N3-T282 functions across the CDI.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:  $$Author:						$$Date:  $
*				David Allouche					18/05/2005
******************************************************************************/
#define C_282_DESC

/* This include file is intended to carry necessary compiler keys */
#include "compile.h"
#include "cdi_proj.h"

#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <string.h>
#include <poll.h>
#include <errno.h>
#include <sys/select.h>
#include <demuxcommon.h>
#include <vgdemuxicamcontrol.h>
#include <vgdemuxicamdescrambler.h>
#include "highhdi3.h"
#include "porting.h"
#include "cdi_porting.h"
#include "cdi.h"
#include "cdi_proj.h"

/* This include file should always stay last in the list of include files */
#include "override.h"


/*************************************************************/

#define INVALID_PID     (0xFFFFFFFF)
#define NUMBER_OF_DESCS	HD_MAX_STREAMS
#define STATUS_OK 0
typedef struct
{
	uint32_t	tpid;
	uint32_t	x_connection;
	int			fd;
} CDI_DESC;


enum
{
DEMUX_ICAMDESCRAMBLER_CHIP_TYPE_DSCR_TAG = 0x11,
DEMUX_ICAMDESCRAMBLER_CHIP_ID_DSCR_TAG,
DEMUX_ICAMDESCRAMBLER_HASH_KEY_DSCR_TAG,
DEMUX_ICAMDESCRAMBLER_KEY_LADDER_DEPTH_DSCR_TAG,
DEMUX_ICAMDESCRAMBLER_FLAG_DSCR_TAG


};

#define CLEAR_CW_DSCR_TAG          0x01

#define MAX_HW_MODULE 3

static DemuxIcamDescramblerGetProperties icamProp[MAX_HW_MODULE];
static DemuxIcamControlCaps	icamCont[MAX_HW_MODULE];

static unsigned char   property_buffer[MAX_HW_MODULE][255];


static CDI_DESC desc[HD_MAX_STREAMS];
static void		*DescSem;

NDS_STATUS EnumurateDevice(unsigned int index, unsigned int type, char* device_name);

/*******************************************************************************
 *
 *  Function Name : N3282_DescInit
 *  Description   : Initialise the N3T282 CDI mapping functionality for descramblers
 *
 *  Parameters    : None
 *
 *  Returns       : 0 on success; non-zero otherwise
 *    
 ******************************************************************************/
int N3282_DescInit (void)
{
	int i,stat;
	
	char			device_name[MAX_DEVICE_NAME_LENGTH];
	int fd;
	

	for ( i = 0; i < HD_MAX_STREAMS; i++ )
	{
		desc[i].x_connection = HD_INVALID_CONNECTION;

	}

	NDS_OS_CreateSemaphore(&DescSem, 1);
	
	/*Read the descrambler VGK properties*/

	for (i=0;i<MAX_HW_MODULE;i++)
	{
		EnumurateDevice(i,CDI_CONTROL_REQUEST,device_name); /*get the control device string*/
	
		fd = open( device_name, O_RDWR );
#ifdef CDI_DESC_FLOW_CONTROL
			CDI_DebugCmd("DESC DEMUX_ICAMCONTROL_GET_CAPS open file", fd);
#endif

		stat=ioctl(fd,  DEMUX_ICAMCONTROL_GET_CAPS,&icamCont[i]);
#ifdef CDI_DESC_FLOW_CONTROL
			CDI_DebugCmd("DESC DEMUX_ICAMCONTROL_GET_CAPS ", stat);
#endif
		close (fd);

		if (icamCont[i].numDescramblers>0) /*check that this module has descramblers*/
		{
			EnumurateDevice(i,CDI_DESC_REQUEST,device_name); /*get the descrambler string*/

			fd= open( device_name, O_RDWR );
#ifdef CDI_DESC_FLOW_CONTROL
			CDI_DebugCmd("DESC DEMUX_ICAMDESCRAMBLER_GET_PROPERTIES open file", fd);
#endif
			icamProp[i].propertiesLength=0;
			icamProp[i].properties=NULL;
			stat=ioctl(fd,  DEMUX_ICAMDESCRAMBLER_GET_PROPERTIES,&icamProp[i]); /*read the properties*/
#ifdef CDI_DESC_FLOW_CONTROL
			CDI_DebugCmd("DESC DEMUX_ICAMDESCRAMBLER_GET_PROPERTIES", stat);
			printf("%d",icamProp[i].propertiesLengthReturned);
			printf("\n");
#endif
			icamProp[i].propertiesLength=icamProp[i].propertiesLengthReturned;
			icamProp[i].properties=&property_buffer[i][0];
			stat=ioctl(fd,  DEMUX_ICAMDESCRAMBLER_GET_PROPERTIES,&icamProp[i]); /*read the properties*/
#ifdef CDI_DESC_FLOW_CONTROL
			CDI_DebugCmd("DESC DEMUX_ICAMDESCRAMBLER_GET_PROPERTIES", stat);
			printf("%d",icamProp[i].propertiesLengthReturned);
			printf("\n");
#endif
			close (fd);

		}

#ifdef CDI_DESC_FLOW_CONTROL
	{
		int j;
		
		for (j=0 ; j< icamProp[i].propertiesLengthReturned ; j++) 
		{
			if ((j % 16) == 0)
				printf("\n");
			printf(" 0x%02X", icamProp[i].properties[j]);
		}
		printf("\n");
 
	}
#endif


		
	}
	return ( 0 );

}
/*******************************************************************************
 *
 *  Function Name : HDX_SetDescrambler
 *  Description   : Configures the descrambler
 *
 *  Parameters    : IN x_connection
 *					IN stream_pid
 *					IN cw
 *					IN key
 *
*  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
 *    
 ******************************************************************************/
NDS_STATUS HDX_ExtendedSetDescrambler(NDS_ULONG x_connection,
                                      NDS_USHORT stream_pid,
                                      int descrambling_key_length,
                                      NDS_BYTE *descrambling_key_descrip,
                                      NDS_ODDEVEN key)
{
	int							i,free_index, rv,j;
	DemuxIcamDescramblerControlWord ddcw;
	char						device_name[MAX_DEVICE_NAME_LENGTH];
	uint8_t						tschan;

#ifdef CDI_DESC_FLOW_CONTROL
   CDI_Debug("NDS.CDI.DESC  HDX_SetDescrambler");
#endif



   if ( CDI_TranslateXconnection(x_connection, CDI_DESC_REQUEST, device_name) ||
		 CDI_TranslateXconnection(x_connection, CDI_TSCHANNEL_ID_REQUEST, (char *)&tschan) )
	{
		return ((NDS_STATUS)HD_RESOURCE_FAIL);
	}




   /*determine if CW is encrypted or clear and prepaer the structure for the ioctl*/

   if (descrambling_key_descrip[0] == CLEAR_CW_DSCR_TAG) /*clear*/
   {
		ddcw.keyFlags = 0;
		ddcw.keyLength = DEMUX_ICAMDESCRAMBLER_KEYSIZE_DVB;

		if ( key == ODD )
		{
			ddcw.keyParity = DEMUX_ICAMDESCRAMBLER_PARITY_ODD;
			ddcw.keyOdd = &descrambling_key_descrip[2];
		}
		else
		{
			ddcw.keyParity = DEMUX_ICAMDESCRAMBLER_PARITY_EVEN;
			ddcw.keyEven = &descrambling_key_descrip[2];
		}
   }else /*CW is encrypted*/
   {
		ddcw.keyFlags=DEMUX_ICAMDESCRAMBLER_KEYFLAG_CWE;
		ddcw.keyLength=descrambling_key_length;
		if ( key == ODD )
		{
			ddcw.keyParity = DEMUX_ICAMDESCRAMBLER_PARITY_ODD;
			ddcw.keyOdd = descrambling_key_descrip;
		}
		else
		{
			ddcw.keyParity = DEMUX_ICAMDESCRAMBLER_PARITY_EVEN;
			ddcw.keyEven = descrambling_key_descrip;
		}
   }
#ifdef CDI_DESC_FLOW_CONTROL

   for (j=0 ; j< descrambling_key_length ; j++) 
		{
			if ((j % 16) == 0)
				printf("\n");
			printf(" 0x%02X", descrambling_key_descrip[j]);
		}
	printf("\n");
    
#endif

/*set the cw to the descrambler*/

	free_index = HD_MAX_STREAMS;

	NDS_OS_RequestSemaphore(DescSem);
	for ( i = 0; i < HD_MAX_STREAMS; i++ )  /*search for open descrambler*/
	{
		if ( (desc[i].tpid == (uint32_t)stream_pid) &&
			 (desc[i].x_connection == (uint32_t)x_connection) )
		{
			rv = ioctl ( desc[i].fd, DEMUX_ICAMDESCRAMBLER_SET_CONTROL_WORD, &ddcw);
#ifdef CDI_DESC_FLOW_CONTROL
			CDI_DebugCmd("DESC DEMUX_DESCRAMBLER_SET_CONTROL_WORD", rv);
#endif
			NDS_OS_ReleaseSemaphore(DescSem);
			return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL : HD_OK));
		}
		if ( desc[i].x_connection == HD_INVALID_CONNECTION )
		{
			free_index = i;
		}
	}

	rv = -1;
	if (free_index != HD_MAX_STREAMS)
	{
		desc[free_index].fd = open( device_name, O_RDWR );
		if (desc[free_index].fd != -1)
		{
			rv = 0;	
			i = free_index;
			desc[i].tpid = (uint32_t)stream_pid;
		}
	}		

	if (!rv)
	{
		rv = ioctl( desc[i].fd, DEMUX_ATTACH_TSCHANNEL, &tschan );
#ifdef CDI_DESC_FLOW_CONTROL
		CDI_DebugCmd("DESC DEMUX_ATTACH_TSCHANNEL", rv);
#endif
	}
	if (!rv)
	{
		rv = ioctl ( desc[i].fd, DEMUX_ICAMDESCRAMBLER_SET_TPID, &(desc[i].tpid));
#ifdef CDI_DESC_FLOW_CONTROL
		CDI_DebugCmd("DESC DEMUX_DESCRAMBLER_ADD_TPID", rv);
#endif
	}
	if (!rv)
	{
		rv = ioctl ( desc[i].fd, DEMUX_ICAMDESCRAMBLER_SET_CONTROL_WORD, &ddcw);
#ifdef CDI_DESC_FLOW_CONTROL
		CDI_DebugCmd("DESC DEMUX_DESCRAMBLER_SET_CONTROL_WORD", rv);
#endif
	}
	if (!rv)
	{
		rv = ioctl ( desc[i].fd, DEMUX_START );
#ifdef CDI_DESC_FLOW_CONTROL
		CDI_DebugCmd("DESC DEMUX_START", rv);
#endif
	}

	if (rv)  
	{
		if ( i != HD_MAX_STREAMS ) /*if we are here we have a problem*/
		{
			desc[i].x_connection = HD_INVALID_CONNECTION;
			close ( desc[i].fd );
		}
	}
	else
	{
		desc[i].x_connection = (uint32_t)x_connection;
	}
	NDS_OS_ReleaseSemaphore(DescSem);	
	return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL : HD_OK));

}
/*******************************************************************************
 *
 *  Function Name : HDX_StopDescrambler
 *  Description   : Stops the descrambler
 *
 *  Parameters    : IN x_connection
 *					IN stream_pid
 *
 *  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
 *    
 ******************************************************************************/
NDS_STATUS HDX_StopDescrambler ( NDS_ULONG x_connection, NDS_USHORT stream_pid )
{
	int				i;
	NDS_STATUS		stat;
	
	stat = HD_RESOURCE_FAIL;
	NDS_OS_RequestSemaphore(DescSem);	
	for ( i = 0; i < HD_MAX_STREAMS; i++ )
	{
		if ((desc[i].tpid == (uint32_t)stream_pid) &&
			(desc[i].x_connection == (uint32_t)x_connection) )
		{
			ioctl ( desc[i].fd, DEMUX_STOP );
			close ( desc[i].fd );
			desc[i].x_connection = HD_INVALID_CONNECTION;
#ifdef CDI_DESC_FLOW_CONTROL
		CDI_Debug("NDS.CDI.DESC  HDX_StopDescrambler");
#endif
			stat = HD_OK;
			break;
		}
	}
	NDS_OS_ReleaseSemaphore(DescSem);	
	return ( stat );
}
/*******************************************************************************
 *
 *  Function Name : HD_SetCaValue
 *  Description   : Sets ca value

 *
 *  Parameters    : IN value
 *
 *  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
 *    
 ******************************************************************************/
NDS_STATUS HD_SetCaValue (NDS_BYTE ca_value)
{
	int				rv, fd;
	char			device_name[MAX_DEVICE_NAME_LENGTH];
	NDS_ULONG		x_connection;

	//replace with real value

// 	x_connection = 0;
// 
// 	if ( CDI_TranslateXconnection(x_connection, CDI_DESC_REQUEST, device_name))
// 		return (HD_RESOURCE_FAIL);
// 
// 	fd = open( device_name, O_RDWR );
// 
// 	rv = ioctl(fd, DEMUX_ICAMDESCRAMBLER_SET_CA_VALUE, &ca_value);
//   
// 	close(fd);

	return (HD_OK);
}


/*******************************************************************************
 *
 *  Function Name : HDX_SetCaValue
 *  Description   : Sets ca value. This function sets the ca value for descrambler device through
 *					all its instances. 
 *
 *  Parameters    : 	IN x_connection
 *							IN value
 *
 *  Returns       : HD_OK on success, HD_RESOURCE_FAIL otherwise
 *    
 ******************************************************************************/
NDS_STATUS HDX_SetCaValue (NDS_ULONG x_connection, NDS_BYTE ca_value)
{
	int				rv, fd;
	char			device_name[MAX_DEVICE_NAME_LENGTH];

// 	if ( CDI_TranslateXconnection(x_connection, CDI_DESC_REQUEST, device_name))
// 		return (HD_RESOURCE_FAIL);
// 
// 	fd = open( device_name, O_RDWR );
// 
// 	rv = ioctl(fd, DEMUX_ICAMDESCRAMBLER_SET_CA_VALUE, &ca_value);
//   
// 	close(fd);

	return (HD_OK);
}



typedef NDS_BYTE uint8_t; 



unsigned int HDX_GetHwModuleProperties(unsigned int   hw_module_id,
                                       unsigned int   property_id,
                                       unsigned int   prop_buffer_length,
                                       unsigned int  *actual_prop_length,
                                       unsigned char *property_buffer)
{

	NDS_BYTE        prop_tag;
    NDS_ULONG       prop_value;
	
	
	switch(property_id)
    {
	case HDX_PROP_DESC_PROPERTIES_INFO:
        {
			
            NDS_BYTE        *chip_desc;
            unsigned int    actual_chip_prob_length;
            unsigned int    desc_len;
			NDS_BYTE stat;
#ifdef CDI_DESC_FLOW_CONTROL
   CDI_Debug("NDS.CDI.DESC  Get Chip Properties");
   printf("NDS.CDI.DESC hw_module= %d \n",hw_module_id );
#endif			
			
			*actual_prop_length = 0;
			if (icamProp[hw_module_id].propertiesLengthReturned	== 0)
				return (HD_RESOURCE_FAIL);

			for (chip_desc = icamProp[hw_module_id].properties;
				(chip_desc < (icamProp[hw_module_id].properties+icamProp[hw_module_id].propertiesLengthReturned));
				 chip_desc += (desc_len + 2))
            {
                desc_len = chip_desc[1];
#ifdef CDI_DESC_FLOW_CONTROL
  
   printf("NDS.CDI.DESC chip_desc[0] %d,chip_desc[1] %d \n",chip_desc[0],chip_desc[1] );
#endif	
                switch (chip_desc[0])
                {
                case DEMUX_ICAMDESCRAMBLER_CHIP_TYPE_DSCR_TAG:
                    prop_tag = HDX_PROP_CHIP_TYPE_TAG;
                    break;
                case DEMUX_ICAMDESCRAMBLER_CHIP_ID_DSCR_TAG:
                    prop_tag = HDX_PROP_CHIP_ID_TAG;
                    break;
                case DEMUX_ICAMDESCRAMBLER_HASH_KEY_DSCR_TAG:
                    prop_tag = HDX_PROP_HASH_KEY_TAG;
                    break;
                case DEMUX_ICAMDESCRAMBLER_KEY_LADDER_DEPTH_DSCR_TAG:
                    prop_tag = HDX_PROP_KEY_LADDER_DEPTH_TAG;
                    break;
				case DEMUX_ICAMDESCRAMBLER_FLAG_DSCR_TAG:
                    prop_tag = HDX_PROP_ENABLE_FLAGS_TAG;
                    break;
                default:
                    continue;
                }
                if ((desc_len + 2) > prop_buffer_length)
                {
                    return(HD_INSUFFICIENT_BUFFER);
                }
                *(property_buffer++) = prop_tag;
                *(property_buffer++) = desc_len;
                memcpy(property_buffer, &chip_desc[2], desc_len);
                property_buffer     += desc_len;
                prop_buffer_length  -= desc_len + 2;
                *actual_prop_length += desc_len + 2;
            }
        }
#ifdef CDI_DESC_FLOW_CONTROL

		
   CDI_Debug("NDS.CDI.DESC  Finish read Chip Properties");


   
#endif
        return(HD_OK);


	case HDX_PROP_ECM_FILTERS:
        prop_tag = HDX_PROP_ECM_FILTERS_TAG;
        prop_value = (NDS_ULONG) icamCont[hw_module_id].numEcmFilters;
        break;

    case HDX_PROP_EMM_FILTERS:
        prop_tag = HDX_PROP_EMM_FILTERS_TAG;
        prop_value = (NDS_ULONG) icamCont[hw_module_id].numEmmFilters;
        break;
    
    case HDX_PROP_DESCRAMBLERS:
        prop_tag = HDX_PROP_DESCRAMBLERS_TAG;
        prop_value = (NDS_ULONG) icamCont[hw_module_id].numDescramblers;
        break;
    
    default:
        return(HD_NOT_RELEVANT);
    }

    if (prop_buffer_length < 6)
    {
        return(HD_INSUFFICIENT_BUFFER);
    }
    *(property_buffer++) = prop_tag;
    *(property_buffer++) = 4;
    UlongToFourBytes(property_buffer, &prop_value);
    *actual_prop_length = 6;
    return(HD_OK);

}

#define MAX_AUX_LEN 10
#define MAX_INPUT_DATA_LEN  240
#define MAX_IN_PARAMS_LEN   (MAX_INPUT_DATA_LEN + MAX_AUX_LEN + 5)


NDS_STATUS HDX_EncryptData (unsigned int input_data_len,
                            const NDS_BYTE *input_data,
                            unsigned int output_buffer_len,
                            unsigned int *actual_output_len,
                            NDS_BYTE *output_buffer)

{
	
	int findDesc,i;
	int fd=0;
	int  stat;
    NDS_BYTE    in_params_desc[MAX_IN_PARAMS_LEN];
	DemuxIcamDescramblerEncryptData encryptData;
	char *device_name="/dev/nds/demux0/icam0/descrambler";

#ifdef CDI_DESC_FLOW_CONTROL
   CDI_Debug("NDS.CDI.DESC  HDX_EncryptData");
#endif
	
    if (input_data_len > MAX_INPUT_DATA_LEN)
    {
        *actual_output_len = 0;
#ifdef CDI_DESC_FLOW_CONTROL
   CDI_Debug("NDS.CDI.DESC  HDX_EncryptData Insufficient Buffer");
#endif
        return(HD_INSUFFICIENT_BUFFER);
    }
		
	

	/*find open descrambler*/
	NDS_OS_Enter_Critical();
	for ( findDesc = 0; findDesc < NUMBER_OF_DESCS; findDesc++ )
	{
		if ( desc[findDesc].x_connection!= HD_INVALID_CONNECTION )
		{
			/*NDS_OS_Exit_Critical();*/
			fd=desc[findDesc].fd;		
			break;

		}
	}	

	NDS_OS_Exit_Critical();

	if (findDesc==NUMBER_OF_DESCS) /*no open descrambler found*/
	{
		fd=open( device_name , O_RDWR);
	}


#ifdef CDI_DESC_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.DESC HDX_EncryptData findDesc=%d  fd=%d", findDesc, fd);
		CDI_Debug(buffer);
	}
#endif

   /* in_params_desc[0] = ENCRYPT_IN_PARAMS_DSCR_TAG;
    in_params_desc[1] = (NDS_BYTE) (input_data_len + MAX_AUX_LEN + 3);
    in_params_desc[2] = 0;
    in_params_desc[3] = (NDS_BYTE) input_data_len;
    memcpy(&in_params_desc[4], input_data, input_data_len);
    in_params_desc[4+input_data_len] = 1;
    memset(&in_params_desc[5+input_data_len], 0, MAX_AUX_LEN);*/


	

	for (i=0;i<1;i++)
	{
	
		/*first read the actual length*/
		encryptData.flags=1;
		encryptData.inputData=input_data;
		encryptData.inputDataLength=(NDS_BYTE)input_data_len;
		encryptData.outputData=NULL;  


#ifdef CDI_DESC_FLOW_CONTROL
			CDI_Debug(("NDS.CDI.DESC HDX_EncryptData before calling DEMUX_ICAMDESCRAMBLER_ENCRYPT_DATA"));
#endif

		stat = ioctl (fd, DEMUX_ICAMDESCRAMBLER_ENCRYPT_DATA,&encryptData);
#ifdef CDI_DESC_FLOW_CONTROL
			CDI_DebugCmd("DESC DEMUX_ICAMDESCRAMBLER_ENCRYPT_DATA", stat);
#endif

		if (stat != STATUS_OK)
		{
			break;
			/*return(stat);*/
		}

		*actual_output_len=(unsigned int)encryptData.outputDataLength;

        if ((output_buffer_len == 0) ||
			(output_buffer == NULL))
		{
			/*return(STATUS_OK);*/
			stat=STATUS_OK;
			break;
		}

		if (*actual_output_len > output_buffer_len)
		{
			/*return(HD_INSUFFICIENT_BUFFER);*/
			stat=HD_INSUFFICIENT_BUFFER;
			break;
		}

		/*second, encrypt the data*/
	   /* in_params_desc[4+input_data_len] = 0;*/
		encryptData.flags=0;
		encryptData.outputData=output_buffer;

		stat = ioctl (fd, DEMUX_ICAMDESCRAMBLER_ENCRYPT_DATA,&encryptData);
#ifdef CDI_DESC_FLOW_CONTROL
		{
		int j;
		CDI_DebugCmd("DESC DEMUX_ICAMDESCRAMBLER_ENCRYPT_DATA", stat);
		for (j=0 ; j<encryptData.outputDataLength  ; j++) 
		{
			if ((j % 16) == 0)
				printf("\n");
			printf(" 0x%02X", 	encryptData.outputData[j]);
		}
		printf("\n");
		}
#endif
		break;
		/*return(stat);*/

	}

	if (findDesc==NUMBER_OF_DESCS) /*no open descrambler found*/
	{
		close(fd);
	}
	return(stat);

	

}



unsigned int HDX_GetNumHwModules(unsigned int* num_hw_modules,
                                unsigned int *hw_configuration_id)
{
    *num_hw_modules=MAX_HW_MODULE;
	*hw_configuration_id=1;
	return 0;
}

unsigned int HDX_GetHwModuleId(unsigned int   module_index,
                               unsigned int   hw_configuration_id,
                               unsigned int  *hw_module_id)
{
	*hw_module_id=module_index;
	return 0;
}


NDS_STATUS EnumurateDevice(unsigned int index, unsigned int type, char* device_name)
{

	char *controlDevice= "/dev/nds/demux0/icam%d/control";
	char *descDevice ="/dev/nds/demux0/icam%d/descrambler";

	switch (type)
	{
	case CDI_CONTROL_REQUEST:

		sprintf(device_name,controlDevice,index);

		break;

	case CDI_DESC_REQUEST:
		
		sprintf(device_name,descDevice,index);

		break;

	default:
		break;

	}
	return 0;
}


NDS_STATUS HDX_SetDescrambler(NDS_ULONG x_connection, NDS_USHORT stream_pid,
                              NDS_BYTE *p_cw, NDS_ODDEVEN key) 
{
   NDS_STATUS Status;
   /* handle 16 byte CW */
#ifdef __NDS_IPTV__
   NDS_BYTE descrip[NEW_CW_SIZE+2];

   memcpy((descrip + 2), p_cw, OLD_CW_SIZE);
   memcpy((descrip + 2 + OLD_CW_SIZE), p_cw, OLD_CW_SIZE);
#else
   NDS_BYTE descrip[HD_CONTROL_WORD_LENGTH+2];

   memcpy((descrip + 2), p_cw, HD_CONTROL_WORD_LENGTH);
#endif

   descrip[0] = CLEAR_CW_DSCR_TAG;
   descrip[1] = sizeof(descrip) - 2;
   Status = HDX_ExtendedSetDescrambler(x_connection,
                                       stream_pid,
                                       (int) sizeof(descrip),
                                       descrip,
                                       key);
   return(Status);
}