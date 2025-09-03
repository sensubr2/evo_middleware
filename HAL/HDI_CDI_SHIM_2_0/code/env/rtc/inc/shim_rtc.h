/*!\file shim_rtc.h
 *  \brief This file contains defines that helps evolution in setting time.
 *  \author Sujith S
 *  \date   18-4-2012
 */
/*CQ=>ULive01493264 - Request to add the RTC Device API in the SHIM - CI_297 */


#ifndef __SHIM_RTC__
#define __SHIM_RTC__


#define IN
#define OUT
#define INOUT

#define RTC_DEVICE_OPEN 	open
#define RTC_DEVICE_IOCTL 	ioctl
#define RTC_DEVICE_CLOSE 	close


HDI_STATUS H2C_OpenSetupRTC(void);  
HDI_STATUS SHIMOpenRtc(void);
HDI_STATUS SHIMCloseRtc(void);

#endif
