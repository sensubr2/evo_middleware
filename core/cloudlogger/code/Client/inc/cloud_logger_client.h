/*******************************************************************************
*           Copyright (c) 2023       : Synamedia                              *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Synamedia pvt Ltd        *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file cloud_logger_client.h
*   \brief  API header file for cloud logger client  component. It exposes
*           all the data structures and API functions of cloud logger client
*
*   \module name cloud_logger_client
*   \author : Niraj Sinha
*
*******************************************************************************/

#ifndef _CLOUD_LOGGER_CLIENT
#define _CLOUD_LOGGER_CLIENT

#include <stdbool.h>
#include <stddef.h>


/*! @file cloud_logger_client.h
*  @brief  API header file for cloud logger.
*
*  It provides all the exposed data structures and interfaces from cloud logger client.
*/

/*check if the compiler is of C++*/
#ifdef __cplusplus
extern "C" {
#endif
/*
 **************************************************************************
 * List of Macros
 **************************************************************************
 */

#define MEM_INFO_BUF_SIZE                   (64)
#define BACKTRACE_FRAMES_MAX_STRING_SIZE    (1024)
#define FIFO_BUFF_SIZE                      (1024)
#define PROCESS_NAME_LENGTH                 (128)
#define TRIGGER_REASON_NAME_LENGTH          (128)

/* Length of csds cmd sample- "ACTION=CSDS;DATA=" */
#define CSDS_CMD_ACTION_LENGTH              (32)

#ifdef IVP_CLOUD_LOGGER_CLIENT_DEBUG_WITH_PRINTF
#define CLOUD_LOGGER_CLIENT_DBG(params) printf("[CL_Client DBG :: %s %d] %s ==> ", __FILE__, __LINE__, __func__); printf params; printf("\n"); fflush(0)
#define CLOUD_LOGGER_CLIENT_ERROR(params) printf("[CL_CLient ERROR :: %s %d] %s ==> ", __FILE__, __LINE__, __func__); printf params; printf("\n"); fflush(0)
#endif /* IVP_CLOUD_LOGGER_CLIENT_DEBUG_WITH_PRINTF */


/**
 * @brief CL_INVALID_FD, defines value of Invalid File Descriptor
 */
#define CLOUD_LOGGER_CLIENT_INVALID_FD           (-1)


/**
 * @brief cloud_logger_client_Status, defines list of Method Return Status.
 */
typedef enum _CL_Client_Status {
    CLOUD_LOGGER_CLIENT_STATUS_FAILED = -1,
    CLOUD_LOGGER_CLIENT_STATUS_SUCCESS = 0
} CL_Client_Status;

/**
 * @brief CL_Client_FileMode, defines list of Modes File can be Opened.
 */
typedef enum _CL_Client_FileMode {
    CLOUD_LOGGER_CLIENT_FILE_MODE_READ_ONLY,
    CLOUD_LOGGER_CLIENT_FILE_MODE_WRITE_ONLY
} CL_Client_FileMode;

/******************************************************************************
*  Function Name : CloudloggerClient_setup
*****************************************************************************/
/*!
*  @brief    This function initializes the cloud logger client
*  @param[_in_] void
*  @return    STATUS
******************************************************************************/
int CloudloggerClient_setup(void);

/******************************************************************************
*  Function Name : CloudloggerClient_destroy
*****************************************************************************/
/*!
*  @brief    This function destroy all the resources created by client module
*  @param:   None
*  @return    STATUS
******************************************************************************/
void CloudloggerClient_destroy(void);

/******************************************************************************
*  Function Name : CloudloggerClient_get_system_info
*****************************************************************************/
/*!
*  @brief    This utility funtion is invoked by the callback function of
*            process crash handlers. This function  shall log the memory info,
*            box uptime and last set of keys pressed.
*  @param[_in_] char* process_name : Name of the UI process
*               meminfo : true- if meminfo needs to be dumped
*               last_key_pressed:: true- if last set of keys pressed by user
*                                  needs to be dumped
*               notify_CL_logController:true- if logs controller needs to be notified
*                                      for pushing logs to cloud
*  @return    void
******************************************************************************/

void CloudloggerClient_get_system_info(char* process_name,bool meminfo,
                            bool last_key_pressed, bool notify_CL_logController);

/******************************************************************************
*  Function Name : CloudloggerClient_persist_logs
*****************************************************************************/
/*!
*  @brief    This utility funtion is called to persist the logs in flash.
*  @param[_in_] void
*  @return    STATUS
******************************************************************************/
int CloudloggerClient_persist_logs(void);

/******************************************************************************
*  Function Name : CloudloggerClient_notify_logController
*****************************************************************************/
/*!
*  @brief    This function is to notify log controller module to upload the logs
*            to cloud and the reson for upload.
*  @param:   [IN]:process name
*            [IN]:trigger reason
             [IN]:payload, this is optional and can be sent as NULL also.
             [IN]:payload_len, 0 if payload is NULL and Non-Zero otherwise
*  @return   STATUS
******************************************************************************/
int CloudloggerClient_notify_logController(char* process_name, char* trigger_reason,
                                           char *payload, size_t payload_len);

/*******************************************************************************
*  Function Name : CloudloggerClient_fifoCreate
*  @brief        : creates Named FIFOs for Cloud logger client Module
*
*  @param:       : IN: fifo name
*  @return       : CL_Client_Status
*
******************************************************************************/
CL_Client_Status CloudloggerClient_fifoCreate (char* fifoPath);

/******************************************************************************
*  Function Name : CloudloggerClient_fifoDestroy
*****************************************************************************/
/*!
*  @brief    destroys the FIFO associated with the given Path.
*  @param:   [IN]:fifoPath: fifo name
*  @return   CL_Client_Status
*             CLOUD_LOGGER_CLIENT_STATUS_SUCCESS on Success
*             CLOUD_LOGGER_CLIENT_STATUS_FAILED on Failure.
 ******************************************************************************/
CL_Client_Status CloudloggerClient_fifoDestroy (char* fifoPath);

/******************************************************************************
* @brief openFifo - Opens FIFO for the given Named Path.
* @param path - FIFO Named Path
* @param mode - Mode for opening Named FIFO
* @param fifoFD - FD of FIFO, If FIFO Open is Success
* @return CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - If FIFO Open is Success,
*         CLOUD_LOGGER_CLIENT_STATUS_FAILED - If FIFO Open Fails.
 ******************************************************************************/
CL_Client_Status CloudloggerClient_openFifo(char* fifoPath,
                                            CL_Client_FileMode mode, int *fifoFD);

/**************************************************************************
* Function name:CloudloggerClient_closeFifo
* @brief closeFifo - Closes FIFO for the given Named Path.
* @param fifoFD - FD of FIFO to be closed
* @return CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - If FIFO Close is Success,
*         CLOUD_LOGGER_CLIENT_STATUS_FAILED - If FIFO Close Fails.
**************************************************************************/
CL_Client_Status CloudloggerClient_closeFifo(int fifoFD);

/*****************************************************************************
* @brief writeFifoData - Writes Data to Named FIFO.
* @param fifoFD - FD of FIFO File
* @param data - Data to be written to FIFO File
* @return CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - If FIFO Data Write is Success,
*         CLOUD_LOGGER_CLIENT_STATUS_FAILED - If FIFO Data Write Fails.
*****************************************************************************/
CL_Client_Status CloudloggerClient_writeFifoData(char* data, int fifoFD);

/*****************************************************************************
* @brief CloudloggerClient_readFifoData - CloudloggerClient_readFifoData
* @param fifoFD - FD of FIFO File
* @param data - Data buffer FIFO File
* @param bytes_read - Bytes Read
* @return CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - If FIFO Data Write is Success,
*         CLOUD_LOGGER_CLIENT_STATUS_FAILED - If FIFO Data Write Fails.
*****************************************************************************/
bool CloudloggerClient_readFifoData(int fifoFD,char* readBuf,
                                                int* bytes_read);

/******************************************************************************
*  Function Name : CloudloggerClient_notifyEMM_toLogController
*****************************************************************************/
/*!
* @brief    This function is to notify log controller module of the EMM arrival
*           for cloud logging action type.
* @param:   [IN]:payload
* @return   CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - If EMM payload processing is Success
*           CLOUD_LOGGER_CLIENT_STATUS_FAILED - If  EMM payload processing is Failed.
******************************************************************************/
CL_Client_Status CloudloggerClient_notifyEMM_toLogController(unsigned char* paylod);

/******************************************************************************
*  Function Name : CloudloggerClient_isLoggingEnabled
*****************************************************************************/
/*!
* @brief    This function is to get the current status of logging enabled or not based on the cloudlogger
*           control config file (/tmp/cloudlogger/config/control.json), which is created using
*           data from project cfg, CSDS, EMM control config data.
* @param:   none
* @return   true - If Logging enabled
*           false - If Logging disabled
******************************************************************************/
bool CloudloggerClient_isLoggingEnabled(void);

/******************************************************************************
*  Function Name : CloudloggerClient_GetLastEMMDetails
*****************************************************************************/
/*!
* @brief    This function is to get the details about last cloud logger
*           control config EMM details received in STB.
* @param:   [OUT] is_valid - whether EMM received data is valid or invalid
* @param:   [OUT] time_stamp - utc time stamp of when the EMM got received in STB
* @return   CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - If EMM is available in STB.
*           CLOUD_LOGGER_CLIENT_STATUS_FAILED - If EMM data not available in STB.
******************************************************************************/
CL_Client_Status CloudloggerClient_GetLastEMMDetails(bool *is_valid, unsigned long int *time_stamp);

#ifdef __cplusplus /*check if the compiler is of C++*/
}
#endif

#endif /* CLOUD_LOGGER_CLIENT */


