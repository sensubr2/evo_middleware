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

#ifndef USE_CASE_2_MAIN_H_
#define USE_CASE_2_MAIN_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "../test_init.h"
#include "common_utils.h"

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

#define MAX_CLIENTS 5
#define MAX_DEVICES 5

/*Max actions*/
#define MAXACTIONS 8

/*********************************************************************************
 * Function Declaration
 ********************************************************************************/

static void init_g_Struct(void);

#if UPNP_HAVE_CLIENT
uint32_t Init_Client(int client_index, const char *ip_address, const char **ReqServList, const char **ReqDevList, int targetsize, Upnp_FunPtr CB_Fun);
void Ctrlpt_destroy_g_Client_Struct(void);
#else
UPNP_INLINE uint32_t Init_Client(int client_index, const char *ip_address, const char **ReqServList, const char **ReqDevList, int targetsize, Upnp_FunPtr CB_Fun){printf("fonction 2 PB !!\n");return 0;}
UPNP_INLINE void Ctrlpt_destroy_g_ClientStruct(void);
#endif


#if UPNP_HAVE_DEVICE
uint32_t Init_Device(int device_index, const char *ip_address, unsigned short * port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_doc_filename);
uint32_t Init_Device2(int device_index, const char *ip_address, unsigned short * port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_doc_filename);
uint32_t Init_Device3(int device_index, const char *ip_address, unsigned short * port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_buffer);
void Device_destroy_g_Device_Struct(void);
#else
uint32_t Init_Device(int device_index, const char *ip_address, unsigned short * port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_doc_filename){printf("fonction 2 PB !!\n");return 0;}
uint32_t Init_Device2(int device_index, const char *ip_address, unsigned short * port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_doc_filename){printf("fonction 2 PB !!\n");return 0;}
uint32_t Init_Device3(int device_index, const char *ip_address, unsigned short * port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_buffer){printf("fonction 2 PB !!\n");return 0;}
UPNP_INLINE void Device_destroy_g_DeviceStruct(void);
#endif

/*********************************************************************************
 * Global Variables
 ********************************************************************************/

/* flag to end the test*/
int g_test_end = 0;


#ifdef __cplusplus
}
#endif
#endif /* USE_CASE_2_MAIN_H_ */
