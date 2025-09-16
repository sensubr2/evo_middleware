
#ifdef STBS
#include <stropts.h> /* (for MOR project) on posix compliant systems there is no sys/ioctl */
#include <poll.h>
#else
#include <sys/ioctl.h> /* ioctl */
#include <sys/poll.h>
#endif

#include <errno.h>





#include <stdarg.h>
#include <stdio.h>		/* to call sprintf() */
#include <string.h>		/* to call strcpy() */
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>

#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>


/* CDI include files */
#include "common.h"
#include "demuxcommon.h"
#ifdef META_SUPPORT_DSS_SYSTEM
#include "dssdemuxcommon.h"
#endif /* META_SUPPORT_DSS_SYSTEM */
#include "raspdemuxrasp.h"
#include "raspdemuxraspcontrol.h"
#include "raspdemuxraspindexer.h"
#ifdef META_SUPPORT_DSS_SYSTEM
#include "dssdemuxrasp.h"
#endif /* META_SUPPORT_DSS_SYSTEM */
#include "rasp_hil.h"

/****************** ERROR RECOVERY WRAPPERS *************************************/

/* if a system call is interrupted - retry up to 5 times */
#define RASP_HIGH_RETRY_COUNT 5

#define I_WRAP(a) \
		{\
		int res, count=0;\
		do{\
			res = a;\
			count++;\
		} while ((res == -1) && (errno == EINTR) && (count < RASP_HIGH_RETRY_COUNT));\
		return res;\
		}


/****************** WRAPPERS FOR FUNCTIONS TO ENABLE MOCK RASP ******************/
#ifdef	MOCK_RASP_DEFINED
#define RHL_CLOSE(desc)	RaspMockClose(desc) 
#else
#define RHL_CLOSE(desc)	close(desc)
#endif


#ifdef	MOCK_RASP_DEFINED
#define RHL_IOCTL0(desc, oper)	RaspMockIoctl0(desc, oper)
#else
#define RHL_IOCTL0(desc, oper)	ioctl(desc, oper)
#endif



#ifdef	MOCK_RASP_DEFINED
#define RHL_IOCTL1(desc, oper, param)	RaspMockIoctl1(desc, oper, param)
#else
#define RHL_IOCTL1(desc, oper, param)	ioctl(desc, oper, param)
#endif



#ifdef	MOCK_RASP_DEFINED
#define RHL_IOCTL1I(desc, oper, param)	RaspMockIoctl1i(desc, oper, param)
#else
#define RHL_IOCTL1I(desc, oper, param)	ioctl(desc, oper, param)
#endif



#ifdef	MOCK_RASP_DEFINED
#define RHL_OPEN(path, mode)	RaspMockOpen(path, mode)
#else
#define RHL_OPEN(path, mode)	open(path, mode)
#endif



#ifdef	MOCK_RASP_DEFINED
#define RHL_POLL(fds, num, timeout)	RaspMockPoll(fds, num, timeout)
#else
#define RHL_POLL(fds, num, timeout)	poll(fds, num, timeout)
#endif


#ifdef	MOCK_RASP_DEFINED
#define RHL_INIT()	RaspMockInit()
#else
#define RHL_INIT()
#endif


#if 0

#ifdef	MOCK_RASP_DEFINED
#define RHL_MW_INIT	RaspMockMwInit
#else
#define RHL_MW_INIT	RaspMwInit
#endif



#ifdef	MOCK_RASP_DEFINED
#define RHL_MW_GET_DEVICE_OWNERSHIP(connectionHandle, raspHighConHandle, device, deviceId)	RaspMockGetDeviceOwnership()
#else
#define RHL_MW_GET_DEVICE_OWNERSHIP RaspMwGetDeviceOwnership(connectionHandle, raspHighConHandle, device, deviceId)
#endif



#ifdef	MOCK_RASP_DEFINED
#define RHL_MW_RELEASE_DEVICE(connectionHandle, raspHighConHandle,device,deviceId)	RaspMockReleaseDevice()
#else
#define RHL_MW_RELEASE_DEVICE(connectionHandle, raspHighConHandle,device,deviceId) RaspMwReleaseDevice(connectionHandle, raspHighConHandle, device, deviceId)
#endif



#ifdef	MOCK_RASP_DEFINED
#define RHL_MW_GET_DEVICE_INFO(connectionHandle, raspHighConHandle, device,pdeviceId,pdeviceName)	RaspMockGetDeviceInfo()
#else
#define RHL_MW_GET_DEVICE_INFO(connectionHandle, raspHighConHandle, device,pdeviceId,pdeviceName) RaspMwGetDeviceInfo(connectionHandle, raspHighConHandle, device,pdeviceId,pdeviceName)
#endif

#endif

XSTATUS sendMsgHighLevel	(RHI_NOTIFY_ID			notifyId,
								 RASP_HIGH_CONTEXT	    raspHighConHandle,
								 const char			   *formatString, ...);


