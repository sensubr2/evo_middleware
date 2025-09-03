/****************************************************************************
 *     Copyright (c) 1998-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdiusb.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3 $
 * $brcm_Date: 10/17/11 5:57p $
 *
 * Module Description:
 * HDI4 USB driver interface
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/usb/hdiusb.c $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   10/17/11 5:57p ksk
 * CSP463699: Check Usb optional feature.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   10/12/11 3:37p ksk
 * CSP463699: Sys option function check.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/27/11 5:00p ksk
 * CSP459315: Check sysConfig for optional sysfunctions.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:43p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/12   6/16/09 12:21p cnovak
 * CSP230317: Expose the OHCI controller on 7325.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/11   6/12/09 3:57p cnovak
 * CSP236445: Remove references to balcore
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/10   5/15/09 3:54p cnovak
 * CSP230317: Left debug enabled.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/9   5/15/09 9:23a cnovak
 * CSP230317: Detab file. No code changes.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/8   5/15/09 9:22a cnovak
 * CSP230317: Updates based on new NonCachedRam testtool.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/7   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/1   4/22/09 2:27p agadre
 * CSP224758: Use the new NEXUS Heap allocator to allocate the USB heap.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/5   11/4/08 5:23p cnovak
 * CSP190903: Port USB fix from M1 branch.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4   9/19/08 1:09p cnovak
 * CSP174702: Replace CPUINT1 with INT1
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/3   8/14/08 3:45p cnovak
 * CSP174702: Use bspcfg for config information
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   7/16/08 1:20p cnovak
 * CSP174702: int1_api.h replaced by int1.h
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   7/14/08 3:07p cnovak
 * CSP174702: Checkpoint. Porting to 7325.
 * 
 * cnovak_97454_NDS_HDI4/3   2/13/08 10:38a cnovak
 * CSP153372: Change size of non-cache memory partition.
 * 
 * cnovak_97454_NDS_HDI4/2   2/11/08 3:47p cnovak
 * CSP153372: Stub call to CORESetUSBHostController for now. Add more
 * comments about alignment to HDIGetNonCachedRam.
 * 
 * cnovak_97454_NDS_HDI4/1   2/7/08 1:22p cnovak
 * CSP153372: Initial Revision - USB driver
 * 
 ***************************************************************************/

#include "type.h"
#include "hditype.h"

#include "hdiusb.h"
#include "hdisys.h"             /* HDIGet/FreeNonCachedRam */

#include "bstd.h"
#include "bkni.h"
#include "bchp_common.h"        /* BCHP_PHYSICAL_OFFSET */
#include "bchp_usb_ctrl.h"
#include "bchp_usb_ehci.h"
#include "bchp_usb_ohci.h"
#if (BCHP_CHIP == 7325)
#include "bchp_usb_ohci1.h"
#endif
#include "bchp_hif_cpu_intr1.h" /* Interrupt IDs */
#include "bcmmips.h"

 
#include "priv/nexus_core.h" /* Magnum handles */

#include "int1.h"   /* INT1_ConnectIsr */

#include "bspcfg.h"

BDBG_MODULE(hdiusb);

/****************************************************************************
    Defines and Constants
****************************************************************************/
/* Need to find a better way to specify this */
#define BCHP_BASE_ADDR   (BCM_K1BASE + BCHP_PHYSICAL_OFFSET)

#if (BSTD_CPU_ENDIAN == BSTD_ENDIAN_BIG)
  #define USB_ENDIAN_CTL    BCHP_USB_CTRL_SETUP_WABO_MASK
#else
  #define USB_ENDIAN_CTL    (BCHP_USB_CTRL_SETUP_FNHW_MASK | BCHP_USB_CTRL_SETUP_BABO_MASK)
#endif

/****************************************************************************
    Structures 
****************************************************************************/
/* Define a Controller Configuration */
typedef struct {
    HDI_USBHC_TYPE eHdiUsbType;
    ULONG          uCtrlBaseAddr;
    ULONG          uInterruptID;
    HDI_USB_FP     pIsrFunc;
} BCMUSB_CtrlrConfig;

/* List of host controller types and associated base addresses. Modify 
   this list as necessary for each chip
*/
static BCMUSB_CtrlrConfig aHostControllers[] = {
	{
		HDI_USBHC_EHCI, 
		(BCHP_USB_EHCI_HCCAPBASE | BCHP_BASE_ADDR),
		BCHP_HIF_CPU_INTR1_INTR_W2_STATUS_USB_EHCI_0_CPU_INTR_SHIFT + 64,
		NULL
	},
	{
		HDI_USBHC_OHCI, 
		(BCHP_USB_OHCI_HcRevision | BCHP_BASE_ADDR),      
		BCHP_HIF_CPU_INTR1_INTR_W2_STATUS_USB_OHCI_0_CPU_INTR_SHIFT + 64,
		NULL
	}  
};

/****************************************************************************
    Static Function Prototypes
****************************************************************************/
static void
BCMUSB_P_ControllerIsr(void * parm1, int parm2);

/****************************************************************************
    Context
****************************************************************************/
typedef struct {
    BREG_Handle hReg;
    ULONG       uNumControllers;
} BCMUSB_Context;

static BCMUSB_Context gUsbContext;
static BCMUSB_Context * pUsbContext = NULL;


/****************************************************************************
    Driver initializtion
****************************************************************************/
HDI_STATUS 
BCMUSB_Init(void)
{
    uint32_t reg;
    const BSPCFG_UsbConfig * pConfig = NULL;

	if((bool)BSPCFG_FEATURE_SUPPORT(Usb) == FALSE){
		/*Nothing to do*/
		return OK;
	}
	
    //BDBG_SetModuleLevel("hdiusb", BDBG_eMsg);

    BDBG_MSG(("BCMUSB_Init"));

    if (pUsbContext != NULL) {
        return BERR_TRACE(NOT_OK);
    }

    pUsbContext = &gUsbContext;

    BKNI_Memset(pUsbContext, 0x00, sizeof(*pUsbContext));

    pUsbContext->hReg = g_NEXUS_pCoreHandles->reg;

    pUsbContext->uNumControllers = 
        sizeof(aHostControllers) / sizeof(aHostControllers[0]);

    BSPCFG_GetUsbConfig(&pConfig);
    BDBG_ASSERT(pConfig);

    {
        int i;
        HDI_STATUS status;
        for (i = 0; i < pUsbContext->uNumControllers; i++) {
            status = CORESetUSBHostController(i, 
                                              aHostControllers[i].eHdiUsbType,
                                              (ULONG *)aHostControllers[i].uCtrlBaseAddr);

            if (status == FEATURE_NOT_SUPPORTED) {
                /* CORE doesn't support USB. No need to continue */
                return BERR_TRACE(NOT_OK);
            }
            if (status != OK) {
                BDBG_ERR(("CORE failed on ctrl %d", i));
                /* Don't know why the core failed, but go ahead and try to 
                   tell it about all controllers. 
                */
            }
        }
    }

    if (pConfig->bExtPwrPolarityHigh) {
        reg = BCHP_USB_CTRL_SETUP_IOC_MASK;
    } else {
        reg = (BCHP_USB_CTRL_SETUP_IPP_MASK | BCHP_USB_CTRL_SETUP_IOC_MASK);
    }
    reg |= USB_ENDIAN_CTL;

    /* Platform power control chip and endianess setup */
    BREG_Write32(pUsbContext->hReg, BCHP_USB_CTRL_SETUP, reg);

    return OK;
}

/****************************************************************************
****************************************************************************/
#if 0
HDI_STATUS 
HDIInitUSBHostController(DEVICE_NO device_no, HDI_USB_FP function_p)
{
    BCMUSB_CtrlrConfig * pController;

	BSPCFG_FEATURE_CHECK(Usb);

    BDBG_MSG(("HDIInitUSBHostController"));

    if (pUsbContext == NULL) {
        return BERR_TRACE(NOT_OK);
    }

    if (device_no >= pUsbContext->uNumControllers) {
        return BERR_TRACE(HARDWARE_RESTRICTION);
    }

    if (function_p == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    pController = &(aHostControllers[device_no]);

    /* Register the CORE's ISR callback function */
    pController->pIsrFunc = function_p;


    /* Enable the Host Controller interrupt */
    INT1_ConnectIsr(pController->uInterruptID, 
                       BCMUSB_P_ControllerIsr, 
                       pUsbContext, 
                       device_no);

    INT1_EnableIsr(pController->uInterruptID);


#if (BCMUSB_TEST_PORT_DETECT == 1)
    hdiusb_p_test_init(pUsbContext, device_no);
#endif

    return OK;
}

#endif
/****************************************************************************
    Central USB interrupt handler. All we do is pass the call to the 
    application-registered ISR.
****************************************************************************/
static void
BCMUSB_P_ControllerIsr(void * parm1, int parm2)
{
    BCMUSB_Context * pUsbContext;
    BCMUSB_CtrlrConfig * pController;

    //BDBG_MSG(("USB Int: %d", parm2));

    if (parm1 == NULL) {
        /* Something bad happened. Our context is a NULL pointer */
        BDBG_ERR(("NULL Context"));
        return;
    }

    pUsbContext = (BCMUSB_Context *)parm1;

    if (parm2 >= pUsbContext->uNumControllers) {
        BDBG_ERR(("Invalid controller #"));
        return;
    }

    pController = &(aHostControllers[parm2]);

    /* Call the registered CORE function */
    if (pController->pIsrFunc != NULL) {
        (pController->pIsrFunc)(parm2);
    }

    return;
}


