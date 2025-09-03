/****************************************************************************
 *  Copyright (c) 2006-2011, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: hdisys.c $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/4 $
 *  $brcm_Date: 10/21/11 1:34a $
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/base/hdisys.c $
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/4   10/21/11 1:34a ksk
 * CSP463699: Fixed pSysContext's null.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/3   10/17/11 5:57p ksk
 * CSP463699: Moved HDIGetNonCachedRam & HDIFreeNonCachedRam from usb.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/2   10/12/11 3:37p ksk
 * CSP463699: Sys option function check.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1   9/27/11 5:00p ksk
 * CSP459315: Moving sys driver from issue21 to issue22 #1.Add sys stubs
 * #2.implement HDIGetNumberOfDevices() and HDIGetDeviceCapability().
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/6   6/29/09 2:42p cnovak
 * CSP239538: In HDIResetSTB, change BKNI_Sleep to BKNI_Delay since we're
 * in a CriticalSection.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/5   6/15/09 5:40p cnovak
 * CSP236456: Add new stubs - required to link with middleware.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4   6/15/09 5:36p cnovak
 * CSP236838: Port the watchdog code from PI to Nexus.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/3   6/12/09 3:58p cnovak
 * CSP236445: Remove references to balcore
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   4/28/09 10:59a cnovak
 * CSP226608: Add HDIDiagnosticsControl() stub function
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   3/24/09 2:29p cnovak
 * CSP207421: Remove old header files.
 *
 * cnovak_97454_NDS_HDI4/4   2/7/08 1:24p cnovak
 * CSP153372: Move functions HDIGet/FreeNonCachedRam to USB driver
 * (hdiusb.c).
 *
 * cnovak_97454_NDS_HDI4/3   10/23/07 1:46p cnovak
 * CSP138679: Implement HDIGet/FreeNonCachedRam using BMEM.
 *
 * cnovak_97454_NDS_HDI4/2   9/23/07 4:04p cnovak
 * CSP114980: Check point. Initial development.
 *
 * cnovak_97454_NDS_HDI4/1   9/17/07 1:47p cnovak
 * CSP114793:
 *
 ***************************************************************************/

/* HDI headers */
#include "type.h"           /* HDI standard types */
#include "hditype.h"        /* HDI_STATUS */
#include "hdisys.h"

/* Nexus headers */
#include "nexus_base.h"
#include "nexus_platform.h"
#include "nexus_watchdog.h"

/* Magnum headers */
#include "bstd.h"
#include "bkni.h"
#include "bspcfg.h"

BDBG_MODULE(hdisys);

/****************************************************************************
    Defines
****************************************************************************/
#define WATCHDOG_TIMEOUT_SECONDS   (5)

typedef struct {
    /* Use BMEM to handle our memory allocation. According to the HDI 4 spec
       section 7.10, the size of the non-cached memory partition must be
       defined in the HDI customization doc. This means we know up front
       how much memory must be allocated
    */
    bool bFirstAllocation;
    uint32_t firstAllocatedOffset;

} BCMSYS_Context;

#include "diagout.h"

#ifdef _DEBUG
#define DBG_MSG_HDISYS(X)        NEXUS_SHIM_MSG(X)
#define DBG_WRN_HDISYS(X)         NEXUS_SHIM_WRN(X)
#define DBG_ERR_HDISYS(X)         NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_HDISYS(X)
#define DBG_WRN_HDISYS(X)
#define DBG_ERR_HDISYS(X)
#endif //_DEBUG

/****************************************************************************
    Module Globals
****************************************************************************/
static bool gbWatchDogEnabled = false;
static BCMSYS_Context pSysContext;


/****************************************************************************
    HDIWatchdogEnable

    Set to watch dog reset frequency. NDS spec says reset must happen at 3+ sec.
    hardware will generate watch dog intr. at 3.5 sec.

    This was originally set to 7 seconds, but QCTools failed. Changing it
    to 5 seconds allows the test to pass
****************************************************************************/
HDI_STATUS
HDIWatchdogEnable(void)
{
    NEXUS_Error rc;

    if (gbWatchDogEnabled == true) {
        return OK;
    }

    rc = NEXUS_Watchdog_SetTimeout(WATCHDOG_TIMEOUT_SECONDS);
    if (rc != NEXUS_SUCCESS)
    {
        DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc [%d]", rc));
        return (NOT_OK);
    }

    gbWatchDogEnabled = true;

    return OK;
}

/****************************************************************************
    HDIWatchdogKick
****************************************************************************/
HDI_STATUS
HDIWatchdogKick(void)
{
    NEXUS_Error rc;

    /* Satify the watch dog, I am running */
    if (gbWatchDogEnabled == true)
    {
        rc = NEXUS_Watchdog_StartTimer();
        if (rc != NEXUS_SUCCESS)
        {
            DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc [%d]", rc));
            return (NOT_OK);
        }
    }
    return OK;
}

/****************************************************************************
    HDIResetSTB
****************************************************************************/
HDI_STATUS
HDIResetSTB(void)
{
    NEXUS_Error rc;

    if (gbWatchDogEnabled == true) {
        rc = NEXUS_Watchdog_StopTimer();
        if (rc != BERR_SUCCESS)
        {
            DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc [%d]", rc));
        }
    }

    /* Set watchdog frequency to shortest. System should reset at once. */
    rc = NEXUS_Watchdog_SetTimeout(NEXUS_WATCHDOG_MIN_TIMEOUT);
    if (rc != NEXUS_SUCCESS)
    {
        DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc [%d]", rc));
        return (NOT_OK);
    }

    rc = NEXUS_Watchdog_StartTimer();
    if (rc != NEXUS_SUCCESS)
    {
        DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc [%d]", rc));
    }

    /* We should disable interrupts until the box resets. Enter a critical section
       to block ISR processing
    */
    BKNI_EnterCriticalSection();

    /* Box is supposed to reset and we're not supposed to exit this function */
    while (1) {
        /* This is just a busy loop. We're not doing anything with the delay, but
           we can't call BKNI_Sleep because we're inside a CriticalSection.
        */
        BKNI_Delay(1000);
    }

    return OK;
}


/****************************************************************************
****************************************************************************/
HDI_STATUS HDIGetNumberOfDevices (HDI_DEVICE_NAME device_name,
                                         DEVICE_NO *num_devices_p)
{
    HDI_STATUS rc = OK;
    const BSPCFG_SysConfig *pSysConfig;

    BSPCFG_GetSysConfig(&pSysConfig);


    if(num_devices_p == NULL)
    {
        DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "num_devices_p is NULL 0x%X", num_devices_p));
        return (PARAMETER_ERROR);
    }

    switch(device_name)
    {
        case HDI_DEVICE_HDMI:
            *num_devices_p = pSysConfig->hdmi.deviceNumber;
        break;

        case HDI_DEVICE_TEXT_DISPLAY:
            *num_devices_p = pSysConfig->textDisplay.deviceNumber;
        break;

        case HDI_DEVICE_POWER:
            *num_devices_p = pSysConfig->power.deviceNumber;
        break;

        default:
            num_devices_p = NULL;
        break;
    }
    return rc;
}

HDI_STATUS HDIGetDeviceCapability (HDI_DEVICE_NAME device_name,
                                          DEVICE_NO device_no,
                                          HDI_DEVICE_CAPABILITY *capability_p)
{
    HDI_STATUS rc = OK;
    const BSPCFG_SysConfig *pSysConfig;

    BSPCFG_GetSysConfig(&pSysConfig);

    if(capability_p == NULL)
    {
        DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "capability_p is NULL 0x%X", capability_p));
        return (PARAMETER_ERROR);
    }

    switch(device_name){
        case HDI_DEVICE_HDMI:
            if(device_no >= pSysConfig->hdmi.deviceNumber)
            {
                DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR 0x%X", PARAMETER_ERROR));
                return (PARAMETER_ERROR);
            }
            capability_p->device_info.hdmi_info_v1 = pSysConfig->hdmi.infoV1[device_no];
        break;

        case HDI_DEVICE_TEXT_DISPLAY:
            if(device_no >= pSysConfig->textDisplay.deviceNumber)
            {
                DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR 0x%X", PARAMETER_ERROR));
                return (PARAMETER_ERROR);
            }
            capability_p->device_info.text_display_info_v1 = pSysConfig->textDisplay.infoV1[device_no];
        break;

        case HDI_DEVICE_POWER:
            if(device_no >= pSysConfig->power.deviceNumber)
            {
                DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR 0x%X", PARAMETER_ERROR));
                return (PARAMETER_ERROR);
            }
            capability_p->device_info.power_device_info_v1 = pSysConfig->power.infoV1[device_no];
        break;

        default:
            DBG_ERR_HDISYS((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HARDWARE_RESTRICTION 0x%X", HARDWARE_RESTRICTION));
            return (HARDWARE_RESTRICTION);
        break;
    }

    capability_p->version = pSysConfig->uVersion;

    return rc;

}

/****************************************************************************
    HDIGetNonCachedRam

    The easiest way to support this function is to use BMEM because it
    handles the alignment and bookkeeping stuff for us. It also works
    better because we pre-allocate a big chunk of contiguous memory,
    meaning we have less to worry about with other random data allocations
    showing up in our cache lines.

    The HDI 4 spec, section 7.10, states that the size of the non-cached
    memory partition must be defined in the HDI customization doc. This
    means we know up front how much memory must be allocated.

    For USB memory allocation, the following must to be observed:
    - EHCI and OHCI descriptors need 4 byte alignment.
    - Some EHCI descriptor structures need 32 byte alignment.
    - The EHCI periodic descriptor table needs 4K alignment.
    - The OHCI periodic descriptor table (HcHCCA) needs 256 byte alignment.
    - DMA buffers must align according to cache line size. This is handled
      by the driver allocation routine and is 16 bytes for the 7401.

    We create our BMEM heap with a minimum alignment of cache line size.
    Do we need to enforce larger alignments, i.e. 256 bytes, here in
    the driver?
****************************************************************************/
HDI_STATUS
HDIGetNonCachedRam(void **non_cached_virt_p, void **non_cached_phys_p, ULONG non_cached_size)
{
    void * pMemory;
    uint32_t memoryOffset;
    NEXUS_PlatformConfiguration platformConfig;
    NEXUS_MemoryAllocationSettings    memorySettings;

    //BDBG_MSG(("HDIGetNonCachedRam: %d", non_cached_size));

    if ((non_cached_virt_p == NULL) || (non_cached_phys_p == NULL)) {
        return (PARAMETER_ERROR);
    }

    if (non_cached_size == 0) {
        return (PARAMETER_ERROR);
    }

    NEXUS_Platform_GetConfiguration(&platformConfig);
    NEXUS_Memory_GetDefaultAllocationSettings(&memorySettings);
    /* Get USB heap pointer from the platform configuration */
    memorySettings.heap = platformConfig.heap[BSPCFG_HeapIdNonCached];;

    if (NEXUS_Memory_Allocate(non_cached_size, &memorySettings, &pMemory) != NEXUS_SUCCESS) {
        return (NOT_OK);
    }

    /* Convert to non-cached address */
    memoryOffset = NEXUS_AddrToOffset(pMemory);

#if 1 /* NDS needs to decide what their definition of a physical address is */
    *non_cached_virt_p = NEXUS_OffsetToUncachedAddr(memoryOffset);
    /* The offset is the physical address */
    *non_cached_phys_p = (void *) memoryOffset;
#else
    *non_cached_phys_p = NEXUS_OffsetToUncachedAddr(memoryOffset);
    *non_cached_virt_p = (void *) memoryOffset;
#endif

    if (pSysContext.bFirstAllocation == false) {
        pSysContext.bFirstAllocation = true;
        pSysContext.firstAllocatedOffset = memoryOffset;
    }

    //BDBG_WRN(("Allocated %d bytes @ %p [%p]", non_cached_size, *non_cached_virt_p, *non_cached_phys_p));


    return OK;
}


/****************************************************************************
    HDIFreeNonCachedRam
****************************************************************************/
HDI_STATUS
HDIFreeNonCachedRam(void *non_cached_virt_p)
{
    uint32_t memoryOffset;
    void *cachedAddress;
    const BSPCFG_SysConfig *pSysConfig;

    if (non_cached_virt_p == NULL) {
        return (PARAMETER_ERROR);
    }

    //BDBG_MSG(("HDIFreeNonCachedRam: non_cached_virt_p = %p", non_cached_virt_p));

    BSPCFG_GetSysConfig(&pSysConfig);

    /* Convert to cached address before freeing */
    memoryOffset = NEXUS_AddrToOffset(non_cached_virt_p);

    if (pSysContext.bFirstAllocation == false)
    {
        return (PARAMETER_ERROR);
    }
    if (memoryOffset < pSysContext.firstAllocatedOffset) {
        return (PARAMETER_ERROR);
    }

    if (memoryOffset > (pSysContext.firstAllocatedOffset + pSysConfig->nonCachedRamSize)) {
        return (PARAMETER_ERROR);
    }

    cachedAddress = NEXUS_OffsetToCachedAddr(memoryOffset);
    NEXUS_Memory_Free(cachedAddress);

    return OK;
}


/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIDiagnosticsControl(HDI_ACTION action, HDI_DEVICE_TYPE device_type, DEVICE_NO device_no, DIAGNOSTIC_INFO *diag_info_p)
{
   return (FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length)
{
    if ((data == NULL) || (actual_length == NULL) || (max_length < 16)) {
        return (PARAMETER_ERROR);
    }

    switch(property){
        case STB_PROPERTY_MANUFACTURER_NAME:
            strcpy(data,"CISCO");
        break;

        case STB_PROPERTY_MANUFACTURER_ID:
            strcpy(data,"FF");
        break;

        case STB_PROPERTY_MODEL_NAME:
            strcpy(data,"REFERENCE");
        break;

        case STB_PROPERTY_MODEL_TYPE:
            strcpy(data,"FF");
        break;

        case STB_PROPERTY_MODEL_VER:
            strcpy(data,"00");
        break;

        case STB_PROPERTY_HW_TYPE:
            strcpy(data,"FF");
        break;

        case STB_PROPERTY_STB_ID:
            strcpy(data,"12345");
        break;

        case STB_PROPERTY_FUSION_OS_PROFILE:
            strcpy(data,"ANDROID");
        break;

        case STB_PROPERTY_FUSION_OS_PROFILE_VER:
            strcpy(data,"V1.2");
        break;

        case STB_PROPERTY_FUSION_OS_SW_VER:
            strcpy(data,"N01");
        break;

        case STB_PROPERTY_COUNTRY:
            strcpy(data,"IN");
        break;

        case STB_PROPERTY_RTE_SW_VER:
            strcpy(data,"F01");
        break;

        case STB_PROPERTY_OPERATOR_SN:
            strcpy(data,"SRL");
        break;

        default:
            return (PARAMETER_ERROR);
        break;
    }

    *actual_length = strlen(data)+1;
    return OK;
}


/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIGetDeviceSoftwareAddress (void** image_address_p)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIUpdateDeviceSoftware (ULONG device_id,
                                           DEVICE_NO device_no,
                                           UBYTE* image_data_p,
                                           ULONG  image_data_size,
                                           ULONG  image_version)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISetRTC (NDS_TIME *rtc_p)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIGetRTC (NDS_TIME *rtc_p)
{
    return (FEATURE_NOT_IMPLEMENTED);
}


