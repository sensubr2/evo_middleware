/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 3
*/

/*
FOS header file for the cablecard helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XOCCARD_H__
#define __NDS_OSI_XOCCARD_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>

/* Definitions and types. */
/* Card Unit Number definitions. */
#define XOCCARD_UNIT_1    (0U)

/* Error definitions. */
#define XOCCARD_ERROR_OK             (0U)
#define XOCCARD_ERROR_NO_MEMORY      (-1U)
#define XOCCARD_ERROR_BUSY           (-2U)
#define XOCCARD_ERROR_UNSPECIFIED    (-10U)

int32_t xoccard_initialise(const int priority);

void xoccard_terminate(void);

uint32_t xoccard_get_card_count(void);

int32_t xoccard_open(uint32_t slot);

int32_t xoccard_close(uint32_t slot);

/* Status definitions. */
#define XOCCARD_STATUS_INVALID                  (0U)
#define XOCCARD_STATUS_INSERTED                 (1U)
#define XOCCARD_STATUS_REMOVED                  (2U)
#define XOCCARD_STATUS_RESET                    (3U)
#define XOCCARD_STATUS_NON_CABLECARD            (4U)
#define XOCCARD_STATUS_UNSUPPORTED_CABLECARD    (5U)

/* Callback Type definitions. */
#define XOCCARD_CALLBACK_ALARM      (0U)
#define XOCCARD_CALLBACK_MESSAGE    (1U)

/* Alarm Type definitions. */
#define XOCCARD_ALARM_CARD_INITIALISED    (0U)
#define XOCCARD_ALARM_CARD_REMOVED        (1U)
#define XOCCARD_ALARM_CARD_MISMATCH       (2U)
#define XOCCARD_ALARM_MESSAGE_RECEIVED    (3U)

/* Card Error definitions. */
#define XOCCARD_CCIF_ERROR_OK                   (0U)
#define XOCCARD_CCIF_ERROR_ER_BIT_SET           (26U)
#define XOCCARD_CCIF_ERROR_INCOMPATIBLE_CARD    (64U)
#define XOCCARD_CCIF_ERROR_CR_BIT_NOT_SET       (66U)
#define XOCCARD_CCIF_ERROR_OTHER                (99U)

/* Get Selection definitions. */
#define XOCCARD_GET_CARD_STATUS                  (0U)
#define XOCCARD_GET_CABLECARD_SUPPORTED          (1U)
#define XOCCARD_GET_LAST_CARD_INTERFACE_ERROR    (2U)

/* XoccardGetInfo structure */
typedef struct XoccardGetInfo_cdi
{
    uint32_t  slot;
    uint32_t  name;
    union
    {
        uint32_t  status;
        uint32_t  cableCardSupported;
        uint32_t  lastInterfaceError;
        uint8_t   reserved[64];
    } u;
} XoccardGetInfo;

int32_t xoccard_get(XoccardGetInfo *query);

/* Set Selection definitions. */
#define XOCCARD_SET_RESET_CARD    (0U)

/* XoccardSetInfo structure */
typedef struct XoccardSetInfo_cdi
{
    uint32_t  slot;
    uint32_t  name;
    union
    {
        uint8_t  reserved[64];
    } u;
} XoccardSetInfo;

int32_t xoccard_set(XoccardSetInfo *query);

typedef void (*xoccard_callback_fp)(uint32_t slot,
                                    uint32_t alarmType,
                                    void *data,
                                    uint32_t size);

int32_t xoccard_add_callback(uint32_t callbackType,
                             xoccard_callback_fp callbackFunction);

int32_t xoccard_remove_callback(uint32_t callbackType);

int32_t xoccard_write(uint32_t slot,
                      uint8_t *data,
                      uint32_t size);

typedef void (*xoccard_extended_channel_callback_fp)(uint32_t slot,
                                                     uint32_t flowId,
                                                     void *data,
                                                     uint32_t size);

int32_t xoccard_extended_channel_add_callback(xoccard_extended_channel_callback_fp callbackFunction);

int32_t xoccard_extended_channel_remove_callback(void);

int32_t xoccard_extended_channel_write(uint32_t slot,
                                       uint32_t flowId,
                                       uint8_t *data,
                                       uint32_t size);

int32_t xoccard_extended_channel_configure_ipu(uint32_t slot,
                                               uint32_t flowId,
                                               uint8_t enable);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XOCCARD_H__ */
/* End of File. */
