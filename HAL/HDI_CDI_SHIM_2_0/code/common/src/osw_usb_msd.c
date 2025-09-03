/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Fusion 1 (F1)
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name             :  osw_usb_msd.c
*  Author                  :  
*  Originated             :  1/July/2009
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   Medapati Arun    $$Date:   Jul 1 2009 14:14:00  $
*  $Revision:   1.0  $$Author:   Sridhar Gaddam $$Date:   Jul 15 2009 14:14:00  $*
******************************************************************************/
/*
CQ=>ULive00751789:PNP Refactoring and  eSATA interface support--v1.49
CQ=>ULive00770278:compilation error in SHIM when USB network feature is enabled for a project--v1.52
CQ=>ULive00778031:PNP notification to CORE called multiple times from SHIM for Unsupported PNP device--v1.56
CQ=>ULive00782578:support for PDL on USB not working--v1.59
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78 
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00900161-(actually modified to address the compilation warnings in viasat platform)
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63, v2.67
CQ=>ULive01471113:Removing dependency between USB helper and SATA MSD in SHIM code CI_313
*/

#ifdef STBS
#include <stdio.h>    /* To remove error C2183 ( STBS - win32 compiler): translation unit is empty (preprocessor generating empty file) */
#endif
#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_ESATA_SUPPORT) 
#include "ucos.h"
#include "hdidebug.h"
#include "osw_iface.h"
#include "common.h"
#include "osw_pnp.h"
#include "shim_debug.h"
#include <stdio.h>
#include <sys/time.h>
#include <time.h>




#define USB_MSD_FILE_NAME		"/NDS/config/usb_msd.cfg"

#ifdef SHIM_CONFIG_USB_MSD_RW_THROUGHPUT
#define MAX_FIFO_BUF_LENGTH         50
#define NUM_TEST_OPERATIONS        10
#define SECTOR_SIZE				(512UL)

#define MAX_INTERNAL_BUFFER_FOR_TESTING  ((4*1024*1024))

/* We need some extra padding because we would be changing the address to sector aligned.
We are giving more than SECTOR_SIZE (512) because it is observed that if we give just 512 the 
throughput values returned are somewhat lower than the normal throughput values. Need to analyze this */
#define EXTRA_PADDING 102400
char *g_MSD_buf=NULL;

static int getNodeValue(char *str,const char *token,long *value);

typedef struct
{
  long noOfReads;
  long noOfWrites;
  long block_size;
  long numIterations;
}MSD_RDWR_PARAMS;

extern int UsbMsdReadFifoFd, UsbMsdWriteFifoFd;
#endif /* SHIM_CONFIG_USB_MSD_RW_THROUGHPUT */

MASK_DEVICE_DETAILS gMaskDevice;/* Details of the device that needs to be masked */

BOOLEAN SHIMisDeviceMasked(ULONG vendorId, ULONG productId, UBYTE *serialNumber);
int SHIMGetMaskDeviceConfiguration(void);
OSW_STATUS OSWTestPnPMassStorageDevice (UBYTE device_no, OSW_PNP_MSD_TEST_TYPE test_type, UBYTE *request_id);

static char *skipSpaces(char *str);
static OSW_STATUS SHIMgetMaskDeviceDetails(char * str, const char * token, MASK_DEVICE_DETAILS *deviceDetails);
/************************************************************************
 *    SHIM_DEV_INFO* SHIMisDeviceMasked(ULONG vendorId, ULONG productId, UBYTE *serialNumber)
 *    FUNCTION   - This function checks whether the inserted device is masked
 *    INPUTS       -  vendorId,productId,serialNumber
 *    OUTPUTS    -   none
 *    TODO         - Change the serialNumber in prototype to char *
 ***********************************************************************/
BOOLEAN SHIMisDeviceMasked(ULONG vendorId, ULONG productId, UBYTE *serialNumber)
{
    BOOLEAN retval = FALSE;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," vendorId : 0x%x productId : 0x%x SerialNumber : %s",vendorId,productId,serialNumber);

    if (vendorId == gMaskDevice.vendorId 
        && productId == gMaskDevice.productId 
        && strcmp((char *)serialNumber, (char *)gMaskDevice.serialNumber) == 0)
    {
        retval = TRUE;
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"The device is not masked"); 
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status - %d",retval);
    return retval;
}

/************************************************************************
 *    char* skipSpaces(char *str)
 *    FUNCTION   -  This API will skip any white spaces in the string 
 *    INPUTS       -   string
 *    OUTPUTS    -   string - with white spaces skipped
 ***********************************************************************/
static char *skipSpaces(char *str)
{
     while ((*str!='\0') && (*str == ' ')) str++;
     return str;
}


/************************************************************************
 *    int SHIMgetMaskDeviceDetails(char * str, const char * token, MASK_DEVICE_DETAILS *deviceDetails)
 *    FUNCTION   -  This API will fill the details about the device that should be ignored by the middleware 
 *    INPUTS       -   string, token
 *    OUTPUTS    -   value 
 ***********************************************************************/
static OSW_STATUS SHIMgetMaskDeviceDetails(char * str, const char * token, MASK_DEVICE_DETAILS *deviceDetails)
{
   char *pos=NULL;
   char tempSerialNumber[50];
   int retval=OSW_OK;
do{
   pos=strstr(str,token);
   if (!pos)
   {
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not find the token in the string");
       retval= OSW_NOT_OK;
       break;
   }   

   pos=(pos+strlen(token));
   pos=skipSpaces(pos);
   if (*pos++ != '=')
   {
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid string. \"=\" not present");
      retval=OSW_NOT_OK;
      break;
   }
    memset(tempSerialNumber,0,strlen(tempSerialNumber));
   sscanf(pos,"%lx,%lx,%s",&deviceDetails->vendorId,&deviceDetails->productId,tempSerialNumber);
   deviceDetails->serialNumber = malloc(strlen(tempSerialNumber)+1);
   if (deviceDetails->serialNumber == NULL)
   {
   	  USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"malloc failed for deviceDetails.serialNumber");
	  retval=OSW_NOT_OK;
      break;
   }
   strcpy((char *)deviceDetails->serialNumber,tempSerialNumber);
}while(0);

  return retval;
}

/************************************************************************
 *    int SHIMGetMaskDeviceConfiguration(void)
 *    FUNCTION   -  This API will read the Mask Device configuration file  
 *    INPUTS       -   None
 *    OUTPUTS    -   -if success it returns 0, otherwise it returns -1 for failure.
 ***********************************************************************/
int SHIMGetMaskDeviceConfiguration(void)
{  
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");       
   char buf[CONFIG_WORD_LENGTH]="";
   FILE *fd;

   fd = fopen(USB_MSD_FILE_NAME,"r");   
   if (!fd)
   {
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Opening the usb_msd.cfg file failed");
      return -1;
   }
   
   USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully opened the %s file to read the msd test params ",USB_MSD_FILE_NAME);
   
   while (fgets(buf,CONFIG_WORD_LENGTH,fd))
   {   
        /* Discard the string if its a comment */
        if (buf[0]=='#') 
        { 
            continue;
        }   

        if(SHIMgetMaskDeviceDetails(buf,MASK_DEVICE, &gMaskDevice) == OSW_OK)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MASK DEVICE DETAILS :Vendor Id - %x, Product Id - %x, SerialNumber - %s",
            gMaskDevice.vendorId,
            gMaskDevice.productId,
            gMaskDevice.serialNumber);
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Check the configuration for Mask Device Params in usb_msd.cfg");
        }
   }

   fclose(fd);
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");       
   return 0;
}
/************************************************************************
 *    OSW_STATUS OSWTestPnPMassStorageDevice(UBYTE device_no, OSW_PNP_MSD_TEST_TYPE test_type, UBYTE *request_id)
 *    FUNCTION   -  This API is an interface provided to CORE using which CORE can request 
 *                          the throughput of the connected device.
 *    INPUTS       -   device_no, test_type
 *    OUTPUTS    -   request_id - Unique id for the test request
 ***********************************************************************/
OSW_STATUS OSWTestPnPMassStorageDevice(UBYTE device_no, OSW_PNP_MSD_TEST_TYPE test_type, UBYTE *request_id)
{
#ifdef SHIM_CONFIG_USB_MSD_RW_THROUGHPUT    
   char fifo_string[MAX_FIFO_BUF_LENGTH];
   /* Currently we are returning device number itself as request id. This has to be changed when we support more than one USB device */
   *request_id = device_no;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Device no = %d, Type = %d, Request id = %d",device_no,test_type,*request_id);    
   sprintf(fifo_string, "%u#%u@%u", test_type, device_no, *request_id);

   /* Write this information on the fifo. The MSD testing thread will be listening on this fifo */
   write(UsbMsdWriteFifoFd, fifo_string, strlen(fifo_string));

   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");       
   return OSW_OK;
#else
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Device no = %d",device_no);    
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"FEATURE not supported!!");       
   return OSW_NOT_OK;
#endif /* SHIM_CONFIG_USB_MSD_RW_THROUGHPUT */
}

#ifdef SHIM_CONFIG_USB_MSD_RW_THROUGHPUT
/************************************************************************
 *    OSW_PNP_MSD_RESULT_CODE DiscardFirstTestResults(const char *dev_name, 
 *                                  MSD_RDWR_PARAMS *rdWrParams)
 *    FUNCTION   -  This API conducts the read/write operations on the device and the results 
 *                  are discarded. This is done to overcome an issue where the results of the first 
 *                  write throughput calculations are always wrong.
 *    INPUTS     -  device_name, rdWrParams
 *    OUTPUTS    -   
 ***********************************************************************/
static OSW_STATUS DiscardFirstTestResults(const char *dev_name, 
                                                      MSD_RDWR_PARAMS *rdWrParams)
{
   int fd, rv, offset=128*512,i;
   struct timeval tv1, tv2;
   char *MSD_buf = NULL;
   unsigned int totalTime;
   unsigned int count;   
   ULONG read_tp,write_tp;
   int retval=OSW_OK;
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Device name = %s",dev_name);     
   read_tp=write_tp=0;

   g_MSD_buf=(char*)malloc( (MAX_INTERNAL_BUFFER_FOR_TESTING+EXTRA_PADDING) );
   if (g_MSD_buf == NULL)
   {
   	  USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"malloc failed for g_MSD_buf");
   	  return OSW_NOT_OK;
   }

   do {
   /* When working in O_DIRECT mode, the address we use should always be sector aligned. */    
   MSD_buf = g_MSD_buf;
   MSD_buf += (SECTOR_SIZE - ((unsigned long) MSD_buf % SECTOR_SIZE));

   /* If noOfReads < noOfWrites this can corrupt the disk. Hence modifying it to noOfWrites */
   if (rdWrParams->noOfReads < rdWrParams->noOfWrites)
     rdWrParams->noOfReads = rdWrParams->noOfWrites;

   /* Check if the memory required for the test operation is sufficient. We have to return error if memory is not sufficient  */
   if (MAX_INTERNAL_BUFFER_FOR_TESTING < (rdWrParams->block_size * rdWrParams->noOfReads))
   {
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Project configuration requires memory not more than %d bytes to be used. ",MAX_INTERNAL_BUFFER_FOR_TESTING);
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"In order to perform the test operation with the selected configuration we need %d bytes.",(rdWrParams->block_size * rdWrParams->noOfReads));
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Returning Error.");   
      retval=OSW_WR_FAILED;
      break;
   }

   /* Open the device in the raw mode */
   fd=open(dev_name,O_RDWR|O_CREAT|O_DIRECT, S_IRWXU|S_IRWXG|S_IRWXO);
   if(fd < 0)
   {
       USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Opening %s failed\n",dev_name);
       retval=OSW_NOT_OK;
       break;
   }
   else
   {
       USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully opened the device %s for testing the read/write throughput",dev_name);
   }

   /* Seek to some offset so that we dont end up corrupting the MBR on the disk */
   rv=lseek(fd, offset, SEEK_SET);

    gettimeofday(&tv1, NULL);
    for(i=0, count=0; 
    (i<rdWrParams->noOfReads)
     && ((count+rdWrParams->block_size) < ((MAX_INTERNAL_BUFFER_FOR_TESTING+EXTRA_PADDING)-(SECTOR_SIZE - ((unsigned long) MSD_buf % SECTOR_SIZE)))); 
    i++)
    {
         rv=read(fd, MSD_buf+count, rdWrParams->block_size);
         if(rv < 0)
         {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"read failed. errno = %d block_size[%d] count[%d]",
                errno, rdWrParams->block_size, count);
            
            close(fd);
            free(g_MSD_buf);
            g_MSD_buf = NULL;
            return OSW_NOT_OK;
         }

         USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"read success. block_size[%d] count[%d]",
                rdWrParams->block_size, count);
         
         count += rv;
    }

    gettimeofday(&tv2, NULL);

    totalTime = (tv2.tv_usec - tv1.tv_usec)/1000;
    totalTime += (tv2.tv_sec - tv1.tv_sec)*1000;

    if (count)
    {
        read_tp += (count/totalTime);
    } 
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"write operation is not required when no data has read");
        close(fd);
        retval=OSW_NOT_OK;
        break;
    }

    lseek(fd, offset, SEEK_SET);

    gettimeofday(&tv1, NULL);
    for(i=0, count=0; i<rdWrParams->noOfWrites; i++)
    {
         rv=write(fd, MSD_buf+count, rdWrParams->block_size);
         if(rv < 0)
         {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"write failed..");
            close(fd);        
            free(g_MSD_buf);
            g_MSD_buf = NULL;
            return OSW_NOT_OK;
         }

         USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"write success. block_size[%d] count[%d]",
                rdWrParams->block_size, count);     
         
         count += rv;
    }
    
    gettimeofday(&tv2, NULL);

    offset += count;
    totalTime = (tv2.tv_usec - tv1.tv_usec)/1000;
    totalTime += (tv2.tv_sec - tv1.tv_sec)*1000;

    if (count)
    {    
        write_tp += (count/totalTime);
    }
 }while(0);
   /* This sleep is necessary. Otherwise we are not getting proper results for the write throughput*/ 
   sleep(2);

   close(fd);
   free(g_MSD_buf);
   g_MSD_buf = NULL;
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");       
   return OSW_OK;
}

/************************************************************************
 *    OSW_PNP_MSD_RESULT_CODE getReadWriteThroughPut(const char *dev_name, 
 *                                                   OSW_PNP_MSD_TEST_TYPE test_type, 
 *                                                   const MSD_RDWR_PARAMS *rdWrParams, 
 *                                                   ULONG *read_tp, 
 *                                                   ULONG *write_tp
 *                                                   )
 *    FUNCTION   -  This API conducts the read/write throughput calculations on the device
 *    INPUTS       -   device_name, test_type, rdWrParams
 *    OUTPUTS    -   read_tp - Read throughput
 *                          write_tp - Write throughput
 ***********************************************************************/
static OSW_PNP_MSD_RESULT_CODE getReadWriteThroughPut(const char *dev_name, 
                                                      OSW_PNP_MSD_TEST_TYPE test_type, 
                                                      MSD_RDWR_PARAMS *rdWrParams, 
                                                      ULONG *read_tp, 
                                                      ULONG *write_tp
                                                      )
{
   int fd, rv, offset=128*512,i,k;
   unsigned int totalTime;
   unsigned int count;
   int iNumWriteFailures=0;
   int iNumReadFailures=0;   
   struct timeval tv1, tv2;
   char *MSD_buf = NULL;   
   int successfulReads = 0;
   ULONG readThroughPut=0,truncatedPortion=0;
   ULONG writeThroughPut=0;
   OSW_PNP_MSD_RESULT_CODE oswErrorCode = OSW_RESULT_OK;
   
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Device name = %s, MSD type = %d test_type[%d]",dev_name,test_type, test_type);    

   /* As there is a problem with the kernel USB Driver the results of the first write operation are
   not reliable, hence discarding the first test results and counting only on the next iteration */
   DiscardFirstTestResults(dev_name,rdWrParams);

   /* Open the device in the raw mode */
   fd=open(dev_name,O_RDWR|O_CREAT|O_DIRECT, S_IRWXU|S_IRWXG|S_IRWXO);
   if(fd < 0)
   {
       USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Opening %s failed\n",dev_name);
       return OSW_NO_DEVICE;
   }
   else
   {
       USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully opened the device %s for testing the read/write throughput",dev_name);
   }

   /* Seek to some offset so that we dont end up corrupting the MBR on the disk */
   lseek(fd, offset, SEEK_SET);

   /* Check if the memory required for the test operation is sufficient. We have to return error if memory is not sufficient  */
   if (MAX_INTERNAL_BUFFER_FOR_TESTING < (rdWrParams->block_size * rdWrParams->noOfReads))
   {
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Project configuration requires memory not more than %d bytes to be used. ",MAX_INTERNAL_BUFFER_FOR_TESTING);
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"In order to perform the test operation with this configuration we need %d bytes.",(rdWrParams->block_size * rdWrParams->noOfReads));
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Returning Error.");   
      close(fd);
      return OSW_WR_FAILED; 
   }

   /* Initialize the read and write throughput as zero's */
   *read_tp=*write_tp=0;   

   g_MSD_buf=(char*)malloc( (MAX_INTERNAL_BUFFER_FOR_TESTING+EXTRA_PADDING) );
   if (g_MSD_buf == NULL)
   {
   	  USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"malloc failed for g_MSD_buf");
   	  return OSW_NOT_OK;
   }
   /* When working in O_DIRECT mode, the address we use should always be sector aligned. */ 
   MSD_buf = g_MSD_buf;
   MSD_buf += (SECTOR_SIZE - ((unsigned long) MSD_buf % SECTOR_SIZE));

    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"\n\nBefore Read: g_MSD_buf[%p] MSD_buf[%p]",
        &g_MSD_buf, &MSD_buf);

   /* Perform the throughput analysis for NUM_TEST_OPERATIONS iterations. This is to get the average results */
   for (k=0;k<NUM_TEST_OPERATIONS;k++)
   {
      gettimeofday(&tv1, NULL);

      for(i=0, count=0, successfulReads =0; 
        (i<rdWrParams->noOfReads) 
        && ((count+rdWrParams->block_size) < ((MAX_INTERNAL_BUFFER_FOR_TESTING+EXTRA_PADDING)-(SECTOR_SIZE - ((unsigned long) MSD_buf % SECTOR_SIZE)))); 
        i++)
      {
         rv=read(fd, MSD_buf+count, rdWrParams->block_size);
         if(rv < 0)
         {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"read failed. errno = %d block-size[%ld] count[%d]",
                errno, rdWrParams->block_size, count);
            iNumReadFailures++;
         }
         else 
         {
            count += rv;
            successfulReads++;
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"read success. block-size[%ld] count[%d]",
                rdWrParams->block_size, count);            
         }
       }

       if (count != 0) 
       {
           USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"read completed. count[%d] read-failures[%d] read-Success[%d]",count, iNumReadFailures,successfulReads);
            
           gettimeofday(&tv2, NULL);

           totalTime = (tv2.tv_usec - tv1.tv_usec)/1000;
           totalTime += (tv2.tv_sec - tv1.tv_sec)*1000;

           /* Calculate the read throughput is in MB/sec */
           count = count/(1024*1024);        
           readThroughPut = ((count*1000))/totalTime;

           /* Truncate the calculated throughput to the nearest integer */
           truncatedPortion = ((count*1000))%totalTime;
           if (truncatedPortion > (totalTime/2)) readThroughPut++;
           
           /* Add the read throughput so that we can finally average it to the number of iterations*/       
           *read_tp += readThroughPut;

           /* If the request is only to perform the read throughput, then ignore testing the write operations */
           if (test_type == OSW_SEQ_RD_THROUGHPUT) continue;
       }
        else
        {
           USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"read Failed. count[%d] read-failures[%d] read-Success[%d]",count, iNumReadFailures,successfulReads);            
        }
              
      /* Seek back to the original offset, so that we can write the same contents what we read earlier */
       lseek(fd, offset, SEEK_SET);

       gettimeofday(&tv1, NULL);
       for(i=0, count=0; (i<rdWrParams->noOfWrites) && (i<successfulReads); i++)
       {
         rv=write(fd, MSD_buf+count, rdWrParams->block_size);
         if(rv < 0)
         {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"write operation failed. errno = %d",errno);
            iNumWriteFailures++;
         }
         else
         {
             count += rv;
         }
       }

       if (count != 0 )
       {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"write completed. count[%d] write-failures[%d] ",count, iNumWriteFailures);      

           gettimeofday(&tv2, NULL);
           
           offset += count;
           
           totalTime = (tv2.tv_usec - tv1.tv_usec)/1000;
           totalTime += (tv2.tv_sec - tv1.tv_sec)*1000;

           count = count/(1024*1024); 
           /* Calculate the write throughput is in MB/sec */

           writeThroughPut = (count*1000/totalTime);

           /* Truncate the calculated throughput to the nearest integer */
           truncatedPortion = ((count*1000))%totalTime;
           if (truncatedPortion > (totalTime/2)) writeThroughPut++;

           /* Add the write throughput so that we can finally average it to the number of iterations*/              
           *write_tp += writeThroughPut;        
       }       
       else
       {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," write failed! count[%d] write-failures[%d] ",count, iNumWriteFailures);    
       }
    }

   /*calculating avg. throughput in MBps */
    if (*read_tp != 0 ) 
    {
        *read_tp = *read_tp/(NUM_TEST_OPERATIONS);
    }
    
    if (*write_tp != 0 )
    {
        *write_tp = *write_tp/(NUM_TEST_OPERATIONS);
    }
    
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"count %d, *read_tp(MBps) %d, *write_tp(MBps) %d\n",count, *read_tp, *write_tp);

    /* Close the file descriptor */
    close(fd);

    /* All the read/write operations were successful, return OSW_RESULT_OK */
    if (iNumReadFailures == 0 && iNumWriteFailures == 0)
    {
       USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," read/write success iNumReadFailures [%d] iNumWriteFailures[%d] ",iNumReadFailures, iNumWriteFailures);    

        oswErrorCode = OSW_RESULT_OK;
    }

    if ((iNumReadFailures > 0) && (iNumReadFailures < (NUM_TEST_OPERATIONS*rdWrParams->noOfReads))) 
    {
         /* This implies that there was atleast one READ operation is successful. We have to check if WRITE operation failed */
         if (iNumWriteFailures > 0) 
         {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSW_WARN_RDWR_FAILED iNumReadFailures [%d] iNumWriteFailures[%d] ",iNumReadFailures, iNumWriteFailures);    

            oswErrorCode = OSW_WARN_RDWR_FAILED;
         }
         else    
         {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSW_WARN_RD_FAILED iNumReadFailures [%d] iNumWriteFailures[%d] ",iNumReadFailures, iNumWriteFailures);    

            oswErrorCode = OSW_WARN_RD_FAILED;
         }
    }
    else if (iNumReadFailures == (NUM_TEST_OPERATIONS*rdWrParams->noOfReads))
    {
         USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSW_RD_FAILED iNumReadFailures [%d] iNumWriteFailures[%d] ",iNumReadFailures, iNumWriteFailures);    

         /* If all the READ operations failed, then return OSW_RD_FAILED */
         oswErrorCode = OSW_RD_FAILED;
    }

    if ((iNumWriteFailures > 0) && (iNumWriteFailures < (NUM_TEST_OPERATIONS*rdWrParams->noOfWrites))) 
    {
         USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSW_WARN_WR_FAILED iNumReadFailures [%d] iNumWriteFailures[%d] ",iNumReadFailures, iNumWriteFailures);    
        
          /* If atleast one write operation is successful, then return OSW_WARN_WR_FAILED */
          oswErrorCode = OSW_WARN_WR_FAILED;
    }
    else if (iNumWriteFailures == (NUM_TEST_OPERATIONS*rdWrParams->noOfWrites))
    {
         USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSW_WR_FAILED iNumReadFailures [%d] iNumWriteFailures[%d] ",iNumReadFailures, iNumWriteFailures);    

         /* If all the WRITE operations failed, then return OSW_WR_FAILED */
          oswErrorCode = OSW_WR_FAILED;
    }
    
    free(g_MSD_buf);
    g_MSD_buf = NULL;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," status[%d]", oswErrorCode);        
    return oswErrorCode;
}

/************************************************************************
 *    int getNodeValue(char *str,const char *token, long *value)
 *    FUNCTION   -  This API will return the value of the token 
 *    INPUTS       -   string, token
 *    OUTPUTS    -   value 
 ***********************************************************************/
static int getNodeValue(char *str,const char *token, long *value)
{
   char *pos;
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"string = %s, token = %s",str, token);    
   pos=strstr(str,token);
   if (!pos)
   {
       USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not find the token in the string");
       return 0;
   }   

   pos=(pos+strlen(token));
   pos=skipSpaces(pos);
   if (*pos++ != '=')
   {
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid string. \"=\" not present");
      return 0;
   }

   *value = atol(pos);
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");    
   return 1;
}
/************************************************************************
 *    int SHIMgetValuesFromMSDconfig(MSD_RDWR_PARAMS *rdWrParams)
 *    FUNCTION   -  This API will read the configuration file and return the configured params 
 *    INPUTS       -   None
 *    OUTPUTS    -   rdWrParams 
 ***********************************************************************/
static int SHIMgetValuesFromMSDconfig(MSD_RDWR_PARAMS *rdWrParams)
{  
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");       
   char buf[CONFIG_WORD_LENGTH]="";
   FILE *fd;

   fd = fopen(USB_MSD_FILE_NAME,"r");   
   if (!fd)
   {
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Opening the usb_msd.cfg file failed");
      return -1;
   }
   
   USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully opened the %s file to read the msd test params ",USB_MSD_FILE_NAME);
   
   while (fgets(buf,CONFIG_WORD_LENGTH,fd))
   {   
        /* Discard the string if its a comment */
        if (buf[0]=='#') 
        { 
           continue;
        }   
 
        if (getNodeValue(buf,NUM_READ_OPERATIONS,&rdWrParams->noOfReads))    
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Number of read operations = %d",rdWrParams->noOfReads);
        }
        else if(getNodeValue(buf,NUM_WRITE_OPERATIONS,&rdWrParams->noOfWrites))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Number of write operations = %d",rdWrParams->noOfWrites);
        }
        else if(getNodeValue(buf,BLOCK_SIZE,&rdWrParams->block_size))   
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Block size = %d", rdWrParams->block_size);
        }
         else if(getNodeValue(buf,NUM_ITERATIONS,&rdWrParams->numIterations))   
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Number of Iterations = %d", rdWrParams->numIterations);
        }
        else if(SHIMgetMaskDeviceDetails(buf,MASK_DEVICE, &gMaskDevice) == OSW_OK)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MASK DEVICE DETAILS:VendorId- %x, ProductId- %x, SerialNumber- %s",
            gMaskDevice.vendorId,
            gMaskDevice.productId,
            gMaskDevice.serialNumber);
        }
	else 
	{
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Check the configuration for Mask Device Params in usb_msd.cfg");
	}
   }

   fclose(fd);
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");       
   return 0;
}


/************************************************************************
 *    void OSW_msdTest_main(MSD_RDWR_PARAMS *rdWrParams)
 *    FUNCTION   -  This is the main task which conducts the throughput calculations and returns
 *                          the results to the CORE
 *    INPUTS       -   None
 *    OUTPUTS    -   None 
 ***********************************************************************/
void OSW_msdTest_main(void *data)
{
    int rv=-1,byte_count;
    struct pollfd pfd;  
    MSD_RDWR_PARAMS rdWrParams={0,0,0};
    char name[NDS_MAX_DEV_LENGTH];
    uint32_t request_id, name_length=NDS_MAX_DEV_LENGTH, device_no;
    OSW_STATUS ret;
    OSW_PNP_MSD_TEST_TYPE test_type;
    OSW_PNP_MSD_RESULT_CODE test_result;
    OSW_PNP_MSD_TEST_RESULT test_results;
    ULONG read_tp=0, write_tp=0;   
    static char msd_event_buffer[MAX_FIFO_BUF_LENGTH + 1];

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"%p",data);    
    /* Read the configuration params from the configuration file */
    rv = SHIMgetValuesFromMSDconfig(&rdWrParams);
    if(rv < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMgetValuesFromMSDconfig failed");
    }

    while(1)
    {
       pfd.fd=UsbMsdReadFifoFd;
       pfd.events=POLLIN|POLLNVAL;
       pfd.revents = 0;

       rv=POLL(&pfd, 1, -1);
        if (rv == -1)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"POLL returned error. errno = %d",errno);
        }
        else
        {
            if (pfd.revents & POLLIN)
            {     
                byte_count=read(pfd.fd, msd_event_buffer,MAX_FIFO_BUF_LENGTH);
                if (byte_count < 0)
                {
                     USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Read returned error. errno = %d",errno);
                     continue; 
                }
                
                sscanf(msd_event_buffer, "%u#%u@%u",&test_type, &device_no, &request_id);
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got data on USB MSD fifo: test_type %d, device_no %d, request_id %d\n",test_type, device_no, request_id);
                ret = SHIMgetUSBDevName(device_no, name, name_length);
                if(ret == OSW_OK)
                {
                    test_result = getReadWriteThroughPut(name, test_type, &rdWrParams, &read_tp, &write_tp);
                    if (test_result != OSW_RESULT_OK)
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"getReadWriteThroughPut failed with error %d",test_result);
                    }

                    test_results.device_no = device_no;
                    test_results.request_id = request_id;
                    test_results.test_type = test_type;                    
                    test_results.result_code = test_result;
                    test_results.read_throughput = read_tp;
                    test_results.write_throughput =write_tp;
                    
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Test Results: read_tp %d, write_tp %d",read_tp,write_tp);                    

                    ret = CORENotifyMSDTestResultInfo(&test_results);
                    if(ret != OSW_OK)
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyMSDTestResultInfo..failed with error %d", ret);
                    }
                }
            }
            else
            {
                 USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"revents other than POLLIN.. revents 0x%x \n", pfd.revents);
            }
       }
    }
  USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");        
}
#endif /* SHIM_CONFIG_USB_MSD_RW_THROUGHPUT */    
#endif /*SHIM_USB_HOTPLUG_MSD_SUPPORT */


