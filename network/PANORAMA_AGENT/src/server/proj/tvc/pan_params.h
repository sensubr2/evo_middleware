
#include "libpan.h"
#ifndef PAN_PARAMS_H
#define PAN_PARAMS_H

/* group ID */
#define PAN_GROUP_MW                   ((PAN_GROUP_t)0U)
#define PAN_GROUP_PAN                  ((PAN_GROUP_t)1U)
#define PAN_GROUP_LAST ((PAN_GROUP_t)2U)

/* group names */
typedef struct PAN_GROUP_NAME_TAG{
	PAN_GROUP_t group;
	const char* name;
} PAN_GROUP_NAME_t;

extern PAN_GROUP_NAME_t panGroupNameTable[PAN_GROUP_LAST];

/* parameters */
#define PAN_PARAM_S_INFO_MANUFACTURER 1
#define PAN_PARAM_S_INFO_MANUFACTURER_OUI 2
#define PAN_PARAM_S_INFO_PRODUCT_CLASS 3
#define PAN_PARAM_S_INFO_SERIAL_NUMBER 4

/* AMS group parameters */
#define PAN_PARAM_S_AMS_EventClasses                  ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x0001U))
#define PAN_PARAM_U_AMS_ForwardEventCount             ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x0002U))
#define PAN_PARAM_B_AMS_ForwardIfEmpty                ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x0003U))
#define PAN_PARAM_U_AMS_ForwardInterval               ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x0004U))
#define PAN_PARAM_E_AMS_ForwardMethod                 ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x0005U))
#define PAN_PARAM_U_AMS_ForwardRandomization          ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x0006U))
#define PAN_PARAM_U_AMS_ForwardTimeout                ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x0007U))
#define PAN_PARAM_S_AMS_ForwardURL                    ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x0008U))
#define PAN_PARAM_U_AMS_MinLiveViewingDuration        ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x0009U))
#define PAN_PARAM_U_AMS_MinPlaybackDuration           ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x000aU))
#define PAN_PARAM_U_AMS_MinSpeedChangeDuration        ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x000bU))
#define PAN_PARAM_U_AMS_SampleID                      ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_AMS)|0x000cU))

/* PAN group parameters */
#define PAN_PARAM_S_PAN_DeviceSummary                 ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x0001U))
#define PAN_PARAM_S_PAN_Description                   ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x0002U))
#define PAN_PARAM_E_PAN_DeviceStatus                  ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x0003U))
#define PAN_PARAM_S_PAN_ProductClass                  ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x0004U))
#define PAN_PARAM_U_PAN_UpTime                        ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x0005U))
#define PAN_PARAM_S_PAN_ConnectionRequestPassword     ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x0006U))
#define PAN_PARAM_S_PAN_ConnectionRequestURL          ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x0007U))
#define PAN_PARAM_S_PAN_ConnectionRequestUsername     ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x0008U))
#define PAN_PARAM_S_PAN_ParameterKey                  ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x0009U))
#define PAN_PARAM_B_PAN_PeriodicInformEnable          ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x000aU))
#define PAN_PARAM_U_PAN_PeriodicInformInterval        ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x000bU))
#define PAN_PARAM_D_PAN_PeriodicInformTime            ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x000cU))
#define PAN_PARAM_S_PAN_URL                           ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x000dU))
#define PAN_PARAM_B_PAN_UpgradesManaged               ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_PAN)|0x000eU))

#define PAN_PARAM_D_PAN_DummyTimestamp 0

#endif /* PAN_PARAMS_H */


