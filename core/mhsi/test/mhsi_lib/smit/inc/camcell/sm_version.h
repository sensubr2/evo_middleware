#ifndef __SM_VERSION_H
#define __SM_VERSION_H

#include "hal_version.h"

#define SM_VERSION                          HAL_VERSION


#define SM_CAMSDK_SUPPORT_KEYLADDER         1
#define SM_CAMSDK_SUPPORT_CIPLUS            1
#define SM_CAMSDK_SUPPORT_ICAM              1

// only for inner

#define SM_CAMSDK_SUPPORT_PINMAP_TYPE_1     0     // CAM hw1.2.1, hw1.2.2, hw1.2.5
#define SM_CAMSDK_SUPPORT_PINMAP_TYPE_3     0     // CAM hw2.2.1
#define SM_CAMSDK_SUPPORT_PINMAP_TYPE_4     0     // CAM hw2.3.0
#define SM_CAMSDK_SUPPORT_PINMAP_TYPE_5     0     // CAM hw3.2.1, hw3.3.3
#define SM_CAMSDK_SUPPORT_PINMAP_TYPE_7     1     // CAM hw4.0.2, hw4.0.3
#define SM_CAMSDK_SUPPORT_PINMAP_TYPE_8     1     // CAM hw4.1.0
#define SM_CAMSDK_SUPPORT_PINMAP_TYPE_9     1     // DONGLE hw 1.0.2
#define SM_CAMSDK_SUPPORT_PINMAP_TYPE_10    1     // CAM hw4.2.0, hw4.2.1

/*
#define LINK_TASK_PRIORITY                  2
#define LINK_TASK_STACK_SIZE                8192
#define _CI_DYNAMIC                         1
*/

#endif // end __SM_VERSION_H

