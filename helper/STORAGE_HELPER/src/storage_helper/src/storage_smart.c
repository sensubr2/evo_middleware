/**
 * @file    storage_smart.c
 * 
 * @verbatim
 *
 * Copyright (c) NDS Limited 2007
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 * 
 * @endverbatim
 *
 * @project         $project $
 * @component       $component $
 * @interface       $filename$
 * @identifier      $id   $
 * @creation        $date $
 * @author          $author $
 * @version         $revision $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief
 * 
 */

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/ 
/*****************************************************************************/
/* storage headers */

/* posix headers */
#include <unistd.h>
#include <stropts.h>
#include <errno.h>


/* private include */
#include <storage_priv.h>

#if defined (_STORAGE_LINUX) /*SMART interface is currently supported for only linux platforms*/

#define STORAGE_SMART_ATTR_FLAGS_PREFAILURE_BIT  (0x01)
#define STORAGE_SMART_ATTR_FLAGS_ONLINE_BIT   (0x02)
#define STORAGE_ATA_COMMAND_DEFAULT_BUFFER_LENGTH 512
#define STORAGE_KELVIN_INCR  273
#define STORAGE_ATTRIBUTE_RAW_VALUE_LENGTH   6
#define STORAGE_ATTRIBUTE_TEMPARATURE_RAW_VALUE_LENGTH   2
#define STORAGE_NUMBER_OF_SMART_ATTRIBUTES  30

extern int32_t g_storageHelperApiInit;
extern pthread_mutex_t * g_storageGlobalMutexLock;
extern listXStoreDeviceInfo * myListXStoreDeviceInfo;

/*Describes 12-byte attribute field*/
struct smart_attribute_s {  
  uint8_t ui8Id;   /*Attribute ID number*/
  uint16_t ui16Flags; /*Status Flags*/
  uint8_t ui8Current; /*Current normalized attribute value*/
  uint8_t ui8Worst;   /*Worst ever normalized attribute value*/
  uint8_t ui8Raw[6];  /*Current raw value*/
  uint8_t ui8Zero_filled; /*Zero filled(00h)*/
}__attribute__ ((packed));

/*Describes 12-byte Attribute threshold field*/
struct smart_threshold_s {
  uint8_t ui8Attrib_id;   /*Attribute ID number*/
  uint8_t ui8Threshold_val; /*Attribute threshold*/
  uint8_t ui8Reserved[10];  /*Reserved*/
}__attribute__((packed));

/*
COMMAND SPECIFIC STRUCTURES:
Input/output reg values and buffers for each command
may be different. We declare a new structure for each command,
for set/get input/output values. These strctures should be declared below.
*/
/*****************************************************************************/
/*** COMMAND SPECIFIC STRUCTURES ******************************************/ 

/**
identify command structure for identify command
*/
struct identify_cmd_data_s
{
uint16_t ui16Words000_081[82];
uint16_t ui16Word082;  /*Commands and Feature sets supported.*/
uint16_t ui16Words083_255[173];
}__attribute__((packed));

/**
Device SMART Data structure for Read Data command
Byte 0 to 361 is vendor specific. These bytes are used for 30 attributes. 
*/
struct smart_read_attribute_values_data_s {
  uint8_t ui8Reserved_000_001[2];   /*Device Attribute data structure revision number*/
  struct smart_attribute_s attribute[STORAGE_NUMBER_OF_SMART_ATTRIBUTES];  /*30 Attributes*/
  uint8_t ui8Reserved_362_511[150];  /*Vendor specific and Data structure checksum*/
}__attribute__ ((packed));

/**
Device Attribute threshold data structure for Read Thresholds command
*/
struct smart_read_attribute_thresholds_data_s {
  uint16_t ui16Revnumber;
  struct smart_threshold_s attrib_thresh[STORAGE_NUMBER_OF_SMART_ATTRIBUTES];
  uint8_t ui8Reserved[150];
}__attribute__((packed));

/*****************************************************************************/
/*****************************************************************************/

/**
Private API declarations to avoid warnings
*/
int storage_execute_ata_command(const XStoreDeviceInfo *pXStoreDeviceInfo,uint8_t ui8Command,void* vpCommand_io_data);
int32_t storage_is_smart_supported(const XStoreDeviceInfo *pXStoreDeviceInfo);
int32_t storage_get_smart_attribute(
                        const XStoreDeviceInfo *pXStoreDeviceInfo,
                        uint8_t                 ui8AttributeID,
                        XStoreSMARTAttribute    *const pXStoreSMARTAttribute);
int storage_is_big_endian(void); /*run time, determine byte ordering*/
void swap_word(char *low);
#if defined (_STORAGE_HELPER_DEBUG)
void print_XStoreSMARTAttribute(XStoreSMARTAttribute *pXStoreSMARTAttribute);
#endif

/*****************************************************************************/
/*** P R I V A T E   I N T E R F A C E ******************************************/ 
/*****************************************************************************/
/**
@brief Display XStoreSMARTAttribute strcute fields
*/
#if defined (_STORAGE_HELPER_DEBUG)
void print_XStoreSMARTAttribute(XStoreSMARTAttribute *pXStoreSMARTAttribute)
{
    printf("Flags = 0x%x normalisedValue = 0x%x worstValue = 0x%x threshold = 0x%x \n",  \
                    (uint32_t)pXStoreSMARTAttribute->attributeFlags,(uint8_t)pXStoreSMARTAttribute->normalisedValue, \
                    (uint8_t)pXStoreSMARTAttribute->worstValue,(uint8_t)pXStoreSMARTAttribute->threshold);
    printf("actualValue[0] = 0x%x actualValue[1] = 0x%x\n",  \
        (uint8_t)pXStoreSMARTAttribute->actualValue[0],(uint8_t)pXStoreSMARTAttribute->actualValue[1]);
    printf("actualValue[2] = 0x%x actualValue[3] = 0x%x\n",  \
        (uint8_t)pXStoreSMARTAttribute->actualValue[2],(uint8_t)pXStoreSMARTAttribute->actualValue[3]);
    printf("actualValue[4 = 0x%x actualValue[5 = 0x%x\n",  \
        (uint8_t)pXStoreSMARTAttribute->actualValue[4],(uint8_t)pXStoreSMARTAttribute->actualValue[5]); 
}
#endif

/**
@brief Swaps a word of two bytes.
*/
void swap_word(char *low){
  char tmp=*low;
  *low=*(low+1);
  *(low+1)=tmp;
  return;
}

/**
@brief Returns 1 if machine is big endian, else 0.
*/
int storage_is_big_endian(void){
  short i=0x0100;
  char *tmp=(char *)&i;
  return *tmp;
}
/**
 ******************************************************************
 *
 * @brief Takes the input from user and fills it into the regiesters
 * according to the command && modifies the output of the ATA command
 * according to user requirement 
 *
 * @param[in]  pXStoreDeviceInfo - XStoreDeviceInfo(device) information
 * @param[in]  ui8Command - ATA command name
 * @param[in/out]  vpCommand_io_data  - the data user wish to send to
 * the command && output data user is interested in. This is a void 
 * pointer and it points to the structure that user declares 
 * according to command.
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int storage_execute_ata_command(const XStoreDeviceInfo *pXStoreDeviceInfo,uint8_t ui8Command,void* vpCommand_io_data)
{
    XStoreATAInRegisters myXStoreATAInRegisters;
    XStoreATAOutRegisters myXStoreATAOutRegisters;
    XStoreATADeviceCommand myXStoreATADeviceCommand;
    int32_t i32Ret;

    DBUG_ENTER("storage_execute_ata_command");

    memset(&myXStoreATAInRegisters, 0, sizeof(XStoreATAInRegisters));
    memset(&myXStoreATAOutRegisters, 0, sizeof(XStoreATAOutRegisters));
    memset(&myXStoreATADeviceCommand, 0, sizeof(XStoreATADeviceCommand));
    myXStoreATADeviceCommand.inAtaRegs = &myXStoreATAInRegisters;
    myXStoreATADeviceCommand.outAtaRegs = &myXStoreATAOutRegisters;   

    /*Common for all commands*/
    myXStoreATAInRegisters.commandReg = (uint8_t)ui8Command;

    /*command specific input*/
    switch(ui8Command)
    {
        case XSTORE_ATA_IDENTIFY_DEVICE:
            myXStoreATADeviceCommand.dataLength = (uint32_t)STORAGE_ATA_COMMAND_DEFAULT_BUFFER_LENGTH;
            myXStoreATADeviceCommand.outBuffer = (uint8_t *)vpCommand_io_data;
            break;
        default: /*default is SMART*/
            myXStoreATAInRegisters.commandReg = (uint8_t )XSTORE_ATA_SMART; /*SMART command*/
            myXStoreATAInRegisters.featuresReg = (uint8_t )ui8Command; /*SMART sub-command*/
            myXStoreATAInRegisters.cylLowReg= (uint16_t)0x4F; /*SMART command's signature for this register*/
            myXStoreATAInRegisters.cylHighReg = (uint16_t)0xC2; /*SMART command's signature for this register*/

            switch(ui8Command)
            {
                case STORAGE_SMART_READ_VALUES:
                    myXStoreATADeviceCommand.dataLength = (uint32_t)STORAGE_ATA_COMMAND_DEFAULT_BUFFER_LENGTH;
                    myXStoreATADeviceCommand.outBuffer = (uint8_t *)vpCommand_io_data;        
                    break;
                case STORAGE_SMART_READ_THRESHOLDS:
                    myXStoreATADeviceCommand.dataLength = (uint32_t)STORAGE_ATA_COMMAND_DEFAULT_BUFFER_LENGTH;
                    myXStoreATADeviceCommand.outBuffer = (uint8_t *)vpCommand_io_data;        
                    break;
				default:
					/*to avoid MISRA warning*/
					break;
            }
			break;
    }

    i32Ret = storage_drive_taskfile(pXStoreDeviceInfo,&myXStoreATADeviceCommand);
    if(i32Ret < 0)
    {
        DBUG_PRINT("storage_execute_ata_command",(" storage_drive_taskfile failed."));
        DBUG_RETURN(-1);
    }

    if((myXStoreATAOutRegisters.statusReg & 0x01U) == 0x01U) /*Check if Error bit is set?*/
    {
        DBUG_PRINT("storage_execute_ata_command",(" ATA Status Register returned error."));
        DBUG_RETURN(-1);
    }   
    DBUG_RETURN(0);
}

/**
 ******************************************************************
 *
 * @brief This function issues INDENTIFY command to verify if SMART is supported or not.
 * Bit 0 of word 82 should be set, if SMART is supported. 
 *
 * @param[in]  pXStoreDeviceInfo - XStoreDeviceInfo(device) information
 *
 * @return 0 if SMART is supported, -1 otherwise
 *
 *******************************************************************
 */
int32_t storage_is_smart_supported(const XStoreDeviceInfo *pXStoreDeviceInfo)
{
    struct identify_cmd_data_s *pIdentify_cmd_data;
    int32_t i32Ret;

    DBUG_ENTER("storage_is_smart_supported");

    pIdentify_cmd_data = (struct identify_cmd_data_s *)sh_malloc(sizeof(struct identify_cmd_data_s));
    if(!pIdentify_cmd_data)
    {
        DBUG_PRINT("storage_is_smart_supported", \
            (" malloc failed for size = %d errno = %d. ",sizeof(struct identify_cmd_data_s),errno));
        set_errno(ENOMEM);
        DBUG_RETURN(-1);
    }
    memset(pIdentify_cmd_data,0,sizeof(struct identify_cmd_data_s));

    i32Ret = storage_execute_ata_command(pXStoreDeviceInfo,(uint8_t)XSTORE_ATA_IDENTIFY_DEVICE,pIdentify_cmd_data);
    if(i32Ret < 0)    
    {
        DBUG_PRINT("storage_is_smart_supported", \
            (" storage_execute_ata_command failed for identify device command."));
        sh_free(pIdentify_cmd_data);
        set_errno(EIO);
        DBUG_RETURN(-1);
    }
    DBUG_PRINT("storage_is_smart_supported", ("Word082 = 0x%x",(uint16_t)pIdentify_cmd_data->ui16Word082));

    /*Identify command returns data in Little Endian order. 
    Each word is 2-byte and should be swapped if big endian.
    But we are interested only in word 82.*/
    if (storage_is_big_endian())
    {
        swap_word((char *)&(pIdentify_cmd_data->ui16Word082));
    }
    
    /* Check  SMART support bit (i.e bit 0) in word 82*/
    if(pIdentify_cmd_data->ui16Word082 & 0x0001U)
    {
        sh_free(pIdentify_cmd_data);
        DBUG_RETURN(0);
    }

    sh_free(pIdentify_cmd_data);
    DBUG_RETURN(-1);
}

/**
 ******************************************************************
 *
 * @brief Prepare Data structe according the ATA command and issue ATA command.
 * Process the ata result according to user requirement.
 *
 * @param[in]  pXStoreDeviceInfo - XStoreDeviceInfo(device) information
 * @param[in]  ui8Command - ATA command name
 * @param[in/out]  pXStoreSMARTAttribute  - the data user wish to send to the command &&
 * output data user is interested in. It depends on the command. 
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_get_smart_attribute(
                        const XStoreDeviceInfo *pXStoreDeviceInfo,
                        uint8_t                 ui8AttributeID,
                        XStoreSMARTAttribute    *const pXStoreSMARTAttribute)
{
    struct smart_read_attribute_values_data_s *pSmart_read_attribute_values_data = NULL;  /*512 byte - attribute data*/
    struct smart_read_attribute_thresholds_data_s *pSmart_read_attribute_thresholds_data = NULL; /*512byte - attribute thresholds*/
    int32_t i32Attr_exist_in_read_values = FALSE,i32Attr_exist_in_read_thresholds = FALSE;
    uint8_t ui8Status = 0U; 
    int32_t i32Ret,i32Count;
    uint16_t ui16Temperature;

    DBUG_ENTER("xstore_get_smart_attribute");
    do
    {
        memset(pXStoreSMARTAttribute,0,sizeof(XStoreSMARTAttribute));
        
        pSmart_read_attribute_values_data = (struct smart_read_attribute_values_data_s *)  \
            sh_malloc(sizeof(struct smart_read_attribute_values_data_s));
        if(!pSmart_read_attribute_values_data)
        {
            DBUG_PRINT("xstore_get_smart_attribute",(" malloc failed for size = %d errno = %d. ",  \
                sizeof(struct smart_read_attribute_values_data_s),errno));
            set_errno(ENOMEM);
            ui8Status = 1U;
            break;      
        }
        pSmart_read_attribute_thresholds_data = (struct smart_read_attribute_thresholds_data_s *) \
            sh_malloc(sizeof(struct smart_read_attribute_thresholds_data_s));
        if(!pSmart_read_attribute_thresholds_data)
        {
            DBUG_PRINT("xstore_get_smart_attribute",(" malloc failed for size = %d errno = %d. ",  \
                sizeof(struct smart_read_attribute_thresholds_data_s),errno));
            set_errno(ENOMEM);
            ui8Status = 1U;
            break;
        }

        memset(pSmart_read_attribute_values_data, 0,sizeof(struct smart_read_attribute_values_data_s));
        memset(pSmart_read_attribute_thresholds_data, 0,sizeof(struct smart_read_attribute_thresholds_data_s));

        /*Enable SMART Feature*/
        i32Ret = storage_execute_ata_command(pXStoreDeviceInfo,STORAGE_SMART_ENABLE,NULL);
        if(i32Ret != 0)
        {
            DBUG_PRINT("xstore_get_smart_attribute",(" storage_execute_ata_command() failed for SMART Enable. "));
            set_errno(EIO);
            ui8Status = 1U;
            break; 
        }
        DBUG_PRINT("xstore_get_smart_attribute",(" SMART Enable is success. "));

        /*Get Attribute*/
        i32Ret = storage_execute_ata_command(pXStoreDeviceInfo,STORAGE_SMART_READ_VALUES,pSmart_read_attribute_values_data);
        if(i32Ret != 0)
        {
            DBUG_PRINT("xstore_get_smart_attribute",(" storage_execute_ata_command() failed for Read Values. "));   
            set_errno(EIO);
            ui8Status = 1U;
            break; 
        }
        DBUG_PRINT("xstore_get_smart_attribute",(" SMART Read Values is success. "));

        /*Get threshold*/
        i32Ret = storage_execute_ata_command(
            pXStoreDeviceInfo,STORAGE_SMART_READ_THRESHOLDS,pSmart_read_attribute_thresholds_data);
        if(i32Ret != 0) 
        {
            DBUG_PRINT("xstore_get_smart_attribute",(" storage_execute_ata_command() failed for Read Thresholds."));  
            set_errno(EIO);
            ui8Status = 1U;
            break; 
        }
        DBUG_PRINT("xstore_get_smart_attribute",(" SMART Read Thresholds is success. "));

        /*Check whether the requested attribute is supported by both 
        STORAGE_SMART_READ_VALUES and STORAGE_SMART_READ_THRESHOLDS commands .*/
        for(i32Count = 0; i32Count < STORAGE_NUMBER_OF_SMART_ATTRIBUTES; i32Count++)
        {
            /*Check Read Data Command buffer contains the requested Attribute*/
            if((uint8_t) ui8AttributeID == (uint8_t)pSmart_read_attribute_values_data->attribute[i32Count].ui8Id)
            {
                i32Attr_exist_in_read_values = TRUE;

                /*SMART READ ATTRIBUTE DATA returns data in Little Endian order. 
                  But only ui16Flags is multi-byte field, so should be swapped. */
                if (storage_is_big_endian())
                {
                    swap_word((char *)&(pSmart_read_attribute_values_data->attribute[i32Count].ui16Flags));
                }
                if((uint16_t)pSmart_read_attribute_values_data->attribute[i32Count].ui16Flags & \
                    (uint16_t)STORAGE_SMART_ATTR_FLAGS_PREFAILURE_BIT)
                {
                    pXStoreSMARTAttribute->attributeFlags |= XSTORE_SMART_ATTR_FLAGS_PREFAILURE;
                }

                if((uint16_t)pSmart_read_attribute_values_data->attribute[i32Count].ui16Flags & \
                    (uint16_t)STORAGE_SMART_ATTR_FLAGS_ONLINE_BIT)
                {
                    pXStoreSMARTAttribute->attributeFlags |= XSTORE_SMART_ATTR_FLAGS_ONLINE;
                }

                pXStoreSMARTAttribute->normalisedValue = \
                    (uint8_t)pSmart_read_attribute_values_data->attribute[i32Count].ui8Current;
                pXStoreSMARTAttribute->worstValue =  \
                    (uint8_t)pSmart_read_attribute_values_data->attribute[i32Count].ui8Worst; 

                pXStoreSMARTAttribute->attributeFlags |= XSTORE_SMART_ATTR_FLAGS_ACTUALVALUE_VALID;            
                

                if((uint8_t)ui8AttributeID == (uint8_t)XSTORE_SMART_ATTRIBUTE_HDD_TEMPERATURE)
                {
                    memcpy(&ui16Temperature,(uint8_t *)&(pSmart_read_attribute_values_data->attribute[i32Count].ui8Raw[0]), \
                        STORAGE_ATTRIBUTE_TEMPARATURE_RAW_VALUE_LENGTH * sizeof(uint8_t));
                    
                    if (storage_is_big_endian()) /*Swap it for incrementing*/
                    {
                        swap_word((char *)&(ui16Temperature));   
                    }
                    
                    ui16Temperature += STORAGE_KELVIN_INCR;
                    
                    DBUG_PRINT("xstore_get_smart_attribute ", ("  ui16Temperature in Kelvin = 0x%x",(uint16_t)ui16Temperature));                    
                    
                    if (storage_is_big_endian())/*Swap back for passing it to client. Client needs char array*/
                    {
                        swap_word((char *)&(ui16Temperature));   
                    }


                    memcpy(&(pXStoreSMARTAttribute->actualValue[0]),(uint8_t *)&ui16Temperature, \
                        STORAGE_ATTRIBUTE_TEMPARATURE_RAW_VALUE_LENGTH * sizeof(uint8_t));                       
                }
                else
                {
                    memcpy(&(pXStoreSMARTAttribute->actualValue[0]), \
                        (uint8_t *)&(pSmart_read_attribute_values_data->attribute[i32Count].ui8Raw[0]), \
                        STORAGE_ATTRIBUTE_RAW_VALUE_LENGTH * sizeof(uint8_t));                
                }
                
            }
            /*Check Read Thresholds Command buffer contains the requested Attribute*/
            if((uint8_t)ui8AttributeID == (uint8_t)pSmart_read_attribute_thresholds_data->attrib_thresh[i32Count].ui8Attrib_id)
            {
                i32Attr_exist_in_read_thresholds = TRUE;
                pXStoreSMARTAttribute->threshold = \
                    (uint8_t)pSmart_read_attribute_thresholds_data->attrib_thresh[i32Count].ui8Threshold_val;
            }      
        }

        /*If Attribute is not supported by the device, set ATTR_FLAGS_NOT_SUPPORTED flag*/
        if(!i32Attr_exist_in_read_values || !i32Attr_exist_in_read_thresholds)
        {
            DBUG_PRINT("xstore_get_smart_attribute ",(" Attribute id (%d) is not supported by device.\n", \
                (uint8_t) ui8AttributeID));
            memset(pXStoreSMARTAttribute, 0, sizeof(XStoreSMARTAttribute));
            pXStoreSMARTAttribute->attributeFlags = (uint16_t)XSTORE_SMART_ATTR_FLAGS_NOT_SUPPORTED;
        }
        else
        {
            DBUG_PRINT("xstore_get_smart_attribute ", \
                (" Attribute id (%d) is supported by device.\n",(uint8_t) ui8AttributeID));
            #if defined (_STORAGE_HELPER_DEBUG)            
                print_XStoreSMARTAttribute(pXStoreSMARTAttribute);
            #endif  
        }
        
    }while(0);

    if(pSmart_read_attribute_values_data)
    {
        sh_free(pSmart_read_attribute_values_data);
    }
    if(pSmart_read_attribute_thresholds_data)
    {
        sh_free(pSmart_read_attribute_thresholds_data);
    }
   
    if ( ui8Status )
    {
        DBUG_RETURN(-1);
    }
    else
    {
        DBUG_RETURN(0);
    }

}

/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/ 
/*****************************************************************************/
/**
 ******************************************************************
 *
 * @brief Get specific attribute details for a specific device
 *
 * @param[in]  device - XStoreDeviceInfo(device) information
 * @param[in]  ui8AttributeID - Attribute Name
 * @param[out] pXStoreSMARTAttribute - This structure holds the details of an attribute
 * returned to client
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_get_smart_attribute(
                        const XStoreDeviceInfo *device,
                        uint8_t                 ui8AttributeID,
                        XStoreSMARTAttribute    *const pXStoreSMARTAttribute)
{
    XStoreDeviceInfo * pXStoreDeviceInfo = NULL;
    int32_t i32Ret;
    uint8_t           ui8Status = 0U; 

    DBUG_ENTER("xstore_get_smart_attribute");

    do
    {
        if (g_storageHelperApiInit != 1)
        {
            DBUG_PRINT("xstore_get_smart_attribute", ("Storage Helper API has not been initialised"));
            DBUG_RETURN(-1);
        }

        if ((device == NULL) || (device->device.name == NULL) || (pXStoreSMARTAttribute == NULL))
        {
            DBUG_PRINT("xstore_get_smart_attribute", ("memory for device is not allocated"));
            DBUG_RETURN(-1);
        }
        switch(ui8AttributeID)
        {
            case XSTORE_SMART_ATTRIBUTE_READ_ERRORS:
            case XSTORE_SMART_ATTRIBUTE_REALLOCATED_SECTORS:
            case XSTORE_SMART_ATTRIBUTE_HDD_TEMPERATURE:
                DBUG_PRINT("xstore_get_smart_attribute",("Attribute id = 0x%x.",(uint8_t)ui8AttributeID));
                break;
            default:
                DBUG_PRINT("xstore_get_smart_attribute",("Attribute id (0x%x)not valid.",(uint8_t)ui8AttributeID));
                DBUG_RETURN(-1);
        }

        i32Ret = storage_mutex_lock(g_storageGlobalMutexLock);
        i32Ret = i32Ret; /*Avoid MISARA Warning */   
        pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, device->device);
        if (pXStoreDeviceInfo == NULL)
        {
            DBUG_PRINT("xstore_get_smart_attribute", ("no such device(%s)",device->device.name));
            set_errno(ENODEV);
            ui8Status = 1U;
            break;
        }
        else
        {
            DBUG_PRINT("xstore_get_smart_attribute", ("deive is ( %s )",device->device.name));
        }

        if (pXStoreDeviceInfo->features & XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH)
        {
#if defined (_STORAGE_LINUX_STB)
            {
                i32Ret = storage_is_smart_supported(pXStoreDeviceInfo);
                if (i32Ret != 0)
                {
                    DBUG_PRINT("xstore_get_smart_attribute", ("SMART is not supported."));
                    set_errno(EIO);
                    ui8Status = 1U;
                    break;
                }
                else
                {
                    DBUG_PRINT("xstore_get_smart_attribute", ("SMART is supported."));
                }                
                
                i32Ret = storage_get_smart_attribute(pXStoreDeviceInfo,(uint8_t)ui8AttributeID,pXStoreSMARTAttribute);
                if (i32Ret != 0)
                {
                    DBUG_PRINT("xstore_get_smart_attribute", ("storage_get_smart_attribute() failed"));
                    ui8Status = 1U;
                    break;
                }
                else
                {
                    DBUG_PRINT("xstore_get_smart_attribute", ("storage_get_smart_attribute() success"));
                }
            }
#endif
        }
        else
        {
            DBUG_PRINT("xstore_get_smart_attribute", ("ATA Passthrough is not supported."));
            set_errno(EIO);
            ui8Status = 1U;
            break;          
        }

        if ( ui8Status )
        {
            break;
        }

        i32Ret = storage_mutex_unlock(g_storageGlobalMutexLock);
        i32Ret = i32Ret; /*Avoid MISARA Warning */
    } while (0) ;

    if ( ui8Status )
    {
        i32Ret = storage_mutex_unlock(g_storageGlobalMutexLock);
        i32Ret = i32Ret; /*Avoid MISARA Warning */
        DBUG_RETURN(-1);
    }
    else
    {
        DBUG_RETURN(0);
    }
}

#else /*Compiling STUBS for non-linux platforms*/
int32_t xstore_get_smart_attribute(
                        const XStoreDeviceInfo *device,
                        uint8_t                 ui8AttributeID,
                        XStoreSMARTAttribute    *const pXStoreSMARTAttribute)
{
#if defined (_STORAGE_HELPER_DEBUG)
	printf("storage_smart.c  xstore_get_smart_attribute: STUB version. returning success.\n");
#endif
	return 0;
	
}
#endif

