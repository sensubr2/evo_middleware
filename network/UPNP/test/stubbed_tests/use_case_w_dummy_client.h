/*
 Copyright (c) NDS Limited 2010

 P R O P R I E T A R Y & C O N F I D E N T I A L

 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the licence that you have entered into with NDS Limited.
 Use of this material without an express licence from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
 */

#ifndef USE_CASE_W_DUMMY_CLIENT_H_
#define USE_CASE_W_DUMMY_CLIENT_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "../test_init.h"
#include "../fifo_helper.h"
#include "common_utils.h"

#include "upnp.h"
#include "upnptools.h"

#define DEFAULT_WEB_DIR "./web"

#define DESC_URL_SIZE 200

/* variables of the "control" service */
#define CONTROL_POWER      0
#define CONTROL_CHANNEL	   1
#define CONTROL_VOLUME     2

/* variables of the "picture" service */
#define PICTURE_ENABLE      0
#define PICTURE_TINT       1
#define PICTURE_CONTRAST   2
#define PICTURE_BRIGHTNESS 3

#define POWER_ON 1
#define POWER_OFF 0

/*Max actions*/
#define MAXACTIONS 8

/*********************************************************************************
 * Device Structures
 ********************************************************************************/
typedef struct _device_service device_service;

/* structures containing data related to a particular device */
typedef struct _Device_Info
{
	/* deviceType of the device*/
	char *DeviceType;
	/* service types of the various services */
	char ** device_ServiceTypes;
	/*Array of service structures*/
	device_service *serv_table;
	/*Device handle returned from sdk*/
	UpnpDevice_Handle Dev_Hnd;
	/* DEVICE Mutex for protecting the global state table data in a multi-threaded, asynchronous environment.
	All functions should lock this mutex before reading or writing the state table data. */
	SYSTEMUTIL_THR_Mutex_t ServTableMutex;
}Device_Info;

/******************************************************************************
 * upnp_action
 *
 * Description:
 *       Prototype for all actions. For each action that a service
 *       implements, there is a corresponding function with this prototype.
 *       Pointers to these functions, along with action names, are stored
 *       in the service table. When an action request comes in the action
 *       name is matched, and the appropriate function is called.
 *       Each function returns UPNP_E_SUCCESS, on success, and a nonzero
 *       error code on failure.
 *
 * Parameters:
 *
 *    SYSTEMUTIL_XML_Document_t request - document of action request
 *    SYSTEMUTIL_XML_Document_t *out - action result
 *    char **errorString - errorString (in case action was unsuccessful)
 *
 *****************************************************************************/

typedef uint32_t (*upnp_action) (Device_Info *dev_Info, SYSTEMUTIL_XML_Document_t request, SYSTEMUTIL_XML_Document_t *out, char **errorString);

/* Structure for storing Service identifiers and state table */
struct _device_service
{
	char UDN[NAME_SIZE]; /* Universally Unique Device Name */
	char ServiceId[NAME_SIZE];
	char ServiceType[NAME_SIZE];
	/* names of the variables contained by the service */
	char *VariableName[MAXVARS];
	/* string values of the variables contained by the service */
	char *VariableStrVal[MAXVARS];
	char *ActionNames[MAXACTIONS];
	/* callback for when service and variable are required*/
	upnp_action actions[MAXACTIONS];
	unsigned int  VariableCount;
};

/*********************************************************************************
 * Function Declaration
 ********************************************************************************/

//uint32_t Init_Client(int client_index, const char *ip_address, unsigned short port, const char **ReqServList, const char **ReqDevList, int targetsize, Upnp_FunPtr CB_Fun);
//uint32_t init_Device(Device_Info * Device_Struct, const char *ip_address, unsigned short port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_doc_filename);
uint32_t init_Device(const char *ip_address, unsigned short port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_doc_filename);
uint32_t init_Device2(const char *ip_address, unsigned short port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, SYSTEMUTIL_XML_Document_t DescDoc, const char *desc_doc_filename);

int send_data2(void *buffer, size_t len, char *rcpt_buffer);

#ifdef __cplusplus
}
#endif
#endif /* USE_CASE_W_DUMMY_SERVER_H_ */
