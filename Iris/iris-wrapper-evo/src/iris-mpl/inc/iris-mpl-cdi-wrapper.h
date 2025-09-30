/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL
*  File Name           : iris-mpl-cdi-wrapper.h
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         : This header provides macro wrapper around CDI system
*                        calls. For mock implementation of CDI, test defines
*                        MPL_TEST_CDI_MOCK_USED and implements the redirection
*                        functions declared in this header file.
*
******************************************************************************/

#ifndef _IRIS_MPL_CDI_WRAPPER_H_
#define _IRIS_MPL_CDI_WRAPPER_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include <sys/types.h>  /* For ssize_t */


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_MPL_CDI_WRAPPER
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
/* Provide option to redirect CDI system call to TEST_CDI_MOCK in unit test */
#ifdef MPL_TEST_CDI_MOCK_USED
/* CDI header files typecast 'request' defines to 'int' even though 'sys/ioctl.h' says
 * 'request' is 'unsigned long'. Since our function is CDI specific, using 'int'.
 */
int MPL_TEST_CDI_MOCK_Ioctl_ptr(int fd, int request, void* param);
ssize_t MPL_TEST_CDI_MOCK_Read(int fd, void *buf, size_t count);
ssize_t MPL_TEST_CDI_MOCK_Write(int fd, const void *buf, size_t count);
int MPL_TEST_CDI_MOCK_Ioctl_Int(int fd, int request, int data);
void * MPL_TEST_CDI_MOCK_Mmap (int no, int size, int mask, int map, int fd, int value);
int MPL_TEST_CDI_MOCK_Munmap (void *ptr, int size);

#define CDI_OPEN(a, b)          MPL_TEST_CDI_MOCK_Open((a), (b))
#define CDI_IOCTL_PTR(a, b, c)  MPL_TEST_CDI_MOCK_Ioctl_ptr((a), (b), (c))
#define CDI_IOCTL_INT(a, b, c) MPL_TEST_CDI_MOCK_Ioctl_Int((a), (b), (c))
#define CDI_POLL(a, b, c)       MPL_TEST_CDI_MOCK_Poll((a), (b), (c))
#define CDI_READ(a, b, c)       MPL_TEST_CDI_MOCK_Read((a), (b), (c))
#define CDI_WRITE(a, b, c)      MPL_TEST_CDI_MOCK_Write((a), (b), (c))
#define CDI_CLOSE(a)            MPL_TEST_CDI_MOCK_Close((a))
#define CDI_MMAP(a, b, c, d, e, f) MPL_TEST_CDI_MOCK_Mmap((a), (b), (c), (d), (e), (f))
#define CDI_MUNMAP(a, b)           MPL_TEST_CDI_MOCK_Munmap((a), (b))
#else
#define CDI_OPEN                open
#define CDI_IOCTL_PTR           ioctl
#define CDI_IOCTL_INT           ioctl
#define CDI_POLL                poll
#define CDI_READ                read
#define CDI_WRITE               write
#define CDI_CLOSE               close
#define CDI_MMAP                mmap
#define CDI_MUNMAP              munmap
#endif

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/** @} IRIS_MPL_CDI_WRAPPER */

#ifdef __cplusplus
}
#endif


#endif /* #ifndef _IRIS_MPL_CDI_WRAPPER_H_ */

