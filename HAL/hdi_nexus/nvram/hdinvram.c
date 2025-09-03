/****************************************************************************
 *     Copyright (c) 1998-2010, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdinvram.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 4/16/10 6:17p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/nvram/hdinvram.c $
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   4/16/10 6:17p ksk
 * CSP308607:  To add HDIReadNvramXt() and HDIWriteNvramXt() to HDI_M3.1
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/7   6/19/09 4:34p cnovak
 * CSP238004: When clearing nvram, we can currently only clear the Nds
 * portion.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/6   6/19/09 1:27p cnovak
 * CSP238004: Split nvram size configuration into NDS size and total size.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/5   4/29/09 3:56p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/1   4/21/09 10:24p ksk
 * CSP224278: To port Nvram to nexus
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/3   4/16/09 2:49p cnovak
 * CSP224255: Add include bkni_multi
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   8/27/08 6:33p cnovak
 * CSP180386: Change names for consistency.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   7/22/08 6:20p cnovak
 * CSP174702: Use new BSPCFG routine to retrieve nvram configuration.
 *
 * cnovak_97454_NDS_HDI4/7   3/12/08 9:24a cnovak
 * CSP153779: Use BKNI_Delay instead of BKNI_Sleep when the settle time is
 * small (currently < 20ms). Reduce read/write settle time from 20ms to
 * 5ms.
 *
 * cnovak_97454_NDS_HDI4/6   3/5/08 2:07p cnovak
 * CSP153779: ReadNvram was using the wrong variable for settle delay.
 *
 * cnovak_97454_NDS_HDI4/5   2/27/08 3:24p cnovak
 * CSP153779: Change NVRAM clear value from 0 to 0xFF.
 *
 * cnovak_97454_NDS_HDI4/4   2/20/08 1:38p cnovak
 * CSP153779: Fix function used to clear NVRAM contents.
 *
 * cnovak_97454_NDS_HDI4/3   2/12/08 4:31p cnovak
 * CSP153779: Cache the NVRAM pages as we access them instead of all at
 * init.
 *
 * cnovak_97454_NDS_HDI4/2   2/11/08 3:56p cnovak
 * CSP153779: Fix issues with shadow mode.
 *
 * cnovak_97454_NDS_HDI4/1   9/26/07 1:54p cnovak
 * CSP115844:
 *
 ***************************************************************************/

#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdinvram.h"

#include "bstd.h"
#include "bkni.h"
#include "bkni_multi.h"
#include "bspcfg.h"

#include "nexus_platform.h"
#include "nexus_i2c.h"

#include "hdinvram_impl.h"


BDBG_MODULE(hdinvram);

/****************************************************************************
	Debug Defines
****************************************************************************/
//#define BCMNVRAM_PRINT_BYTES
//#define BCMNVRAM_CLEAR_NVRAM
//#define BCMNVRAM_HARDWARE_STUB

/****************************************************************************
	Defines and Constants
****************************************************************************/
#define BCMNVRAM_MAX_PAGES          512
/* If the settle delay is small enough, use BKNI_Delay (blocking) instead
   of BKNI_Sleep (non-blocking). BKNI_Sleep can only operate at the granularity
   of the OS timer tick, which is currently 10ms
*/
#define SLEEP_NOT_DELAY_THRESHOLD   20

/****************************************************************************
	Context
****************************************************************************/
typedef struct {

	NEXUS_I2cHandle  hI2c;
	BKNI_MutexHandle hNvramMutex;
	/* Pointer to our NVRAM config. The config stucture is owned by bspcfg. */
	const BSPCFG_NvramConfig * pNvramConfig;
	/* Calculate & store the end of the image so we don't have to do
	   it each time there's a read/write.
	   The maajority of the nvram is reserved for NDS, but a small portion is
	   available for OEM use. Keep track of both.
	*/
	ULONG uNvramNdsEndOffset;
	ULONG uNvramTotalEndOffset;

	/* Data Buffer for shadow mode */
	UBYTE   * pNvramBuffer;
	BOOLEAN bPageIsCached[BCMNVRAM_MAX_PAGES];

} BCMNVRAM_Context;

static BCMNVRAM_Context gNvramContext;

/****************************************************************************
	Static Function Prototypes
****************************************************************************/
static HDI_STATUS
BCMNVRAM_P_PrintBytes(UBYTE * pBuffer, ULONG uNumBytes);
static HDI_STATUS
BCMNVRAM_P_ReadNvram(ULONG offset, ULONG length, UBYTE *nvram_data_p);
static HDI_STATUS
BCMNVRAM_P_CheckPageCache(ULONG ulFirstPageNum, ULONG ulLastPageNum, ULONG ulPageSize);
static HDI_STATUS
BCMNVRAM_P_ClearNvram(UBYTE *pBuffer, ULONG uSize, UBYTE uValue);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMNVRAM_Init(void)
{
	BERR_Code rc;
	ULONG uNvramNdsSize;
	ULONG uNvramTotalSize;
	ULONG uNvramPageSize;

	NEXUS_PlatformConfiguration platformConfiguration;

//	BDBG_SetModuleLevel("hdinvram", BDBG_eMsg);
//	BDBG_SetModuleLevel("hdinvram", BDBG_eWrn);

	BDBG_MSG(("HDINvramInit"));

	BKNI_Memset(&gNvramContext, 0, sizeof(gNvramContext));

	if (BERR_SUCCESS != BKNI_CreateMutex(&(gNvramContext.hNvramMutex))) {
		BDBG_ERR(("Unable to create I2C mutex"));
		return NOT_OK;
	}

	/* Point at a flash description structure. Will need to get more
	   flexible with this
	*/
	rc = BSPCFG_GetNvramConfig(&(gNvramContext.pNvramConfig));
	BDBG_ASSERT(gNvramContext.pNvramConfig);
	if(rc != BERR_SUCCESS)
	{
		return rc;
	}

	NEXUS_Platform_GetConfiguration(&platformConfiguration);
	gNvramContext.hI2c = platformConfiguration.i2c[gNvramContext.pNvramConfig->uI2cBusNo];

	uNvramNdsSize = gNvramContext.pNvramConfig->uNvramNdsSize;
	uNvramTotalSize = gNvramContext.pNvramConfig->uNvramTotalSize;
	uNvramPageSize = gNvramContext.pNvramConfig->uNvramPageSize;

	gNvramContext.uNvramNdsEndOffset = gNvramContext.pNvramConfig->uNvramStart + uNvramNdsSize - 1;
	gNvramContext.uNvramTotalEndOffset = gNvramContext.pNvramConfig->uNvramStart + uNvramTotalSize - 1;

	BDBG_MSG(("NVRAM (NDS) Start: %x End: %x",
		gNvramContext.pNvramConfig->uNvramStart, gNvramContext.uNvramNdsEndOffset));
	BDBG_MSG(("NVRAM (TTL) Start: %x End: %x",
		gNvramContext.pNvramConfig->uNvramStart, gNvramContext.uNvramTotalEndOffset));

	if ((uNvramTotalSize / uNvramPageSize) > BCMNVRAM_MAX_PAGES) {
		BDBG_ERR(("Cache bitmap isn't big enough. Is %d Need %d",
				BCMNVRAM_MAX_PAGES, (uNvramTotalSize / uNvramPageSize)));

		return BERR_TRACE(NOT_OK);
	}

	/* Allocate our NVRAM cache buffer. Must be based on the full NVRAM size */
	gNvramContext.pNvramBuffer = BKNI_Malloc(uNvramTotalSize);
	if (gNvramContext.pNvramBuffer == NULL) {
		BDBG_ERR(("Unable to allocate %d bytes for shadow buffer", uNvramTotalSize));
		return NOT_OK;
	}

	#ifdef BCMNVRAM_CLEAR_NVRAM
		BCMNVRAM_P_ClearNvram(gNvramContext.pNvramBuffer, uNvramNdsSize, 0xFF);
	#else
		BSTD_UNUSED(BCMNVRAM_P_ClearNvram);
	#endif

	#ifdef BCMNVRAM_HARDWARE_STUB
	{
		int i;
		for (i = 0; i < BCMNVRAM_MAX_PAGES; i++) {
			gNvramContext.bPageIsCached[i] = TRUE;
		}
		BKNI_Memset(gNvramContext.pNvramBuffer, 0x00, uNvramTotalSize);
	}
	#endif

	/* Inform the core */
	CORESetNumNvramBytes((USHORT)uNvramNdsSize);
	CORESetNumNvramBytesXt(uNvramNdsSize);

	return OK;
}
/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIReadNvram(USHORT offset, USHORT length, UBYTE *nvram_data_p)
{
	return HDIReadNvramXt((ULONG)offset, (ULONG)length, nvram_data_p);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIReadNvramXt(ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
	UBYTE *pucBuffer;
	ULONG ulPageNum;
	ULONG ulLastPageNum;
	ULONG ulPageSize;
	HDI_STATUS status = OK;

	/* Parameter checking */
	if ((nvram_data_p == NULL) ||
		(length == 0) ||
		((offset+length-1) > gNvramContext.uNvramNdsEndOffset)) {

		return BERR_TRACE(PARAMETER_ERROR);
	}

	BKNI_AcquireMutex(gNvramContext.hNvramMutex);

	BDBG_WRN(("[%d] Read %d @ %d", OSGetTaskID(), length, offset));

	do {
		/* Figure out which pages need to be loaded into our "cache" */
		ulPageSize = gNvramContext.pNvramConfig->uNvramPageSize;
		ulPageNum = offset / ulPageSize;
		ulLastPageNum = (offset+length-1) / ulPageSize;

		status = BCMNVRAM_P_CheckPageCache(ulPageNum, ulLastPageNum, ulPageSize);

		if (status != OK) {
			BDBG_ERR(("Failed page load"));
			break;
		}

		/* Read the cached NVRAM contents */
		pucBuffer = &(gNvramContext.pNvramBuffer[offset]);
		BKNI_Memcpy(nvram_data_p, pucBuffer, length);

		/* Bytes are only dumped when debugging is turned on */
		BCMNVRAM_P_PrintBytes(nvram_data_p, length);
	}
	while(0);

	BKNI_ReleaseMutex(gNvramContext.hNvramMutex);

	return status;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIWriteNvram(USHORT offset, USHORT length, UBYTE *nvram_data_p)
{
	return HDIWriteNvramXt((ULONG)offset, (ULONG)length, nvram_data_p);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIWriteNvramXt(ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
	ULONG ulPageSize;
	UBYTE ulPageOffset;
	ULONG ulPageNum;
	USHORT wAddr;
	ULONG ulWriteSize;
	HDI_STATUS status = OK;

	/* Parameter checking */
	if ((nvram_data_p == NULL) ||
		(length == 0) ||
		((offset+length-1) > gNvramContext.uNvramNdsEndOffset)) {

		return BERR_TRACE(PARAMETER_ERROR);
	}

	BKNI_AcquireMutex(gNvramContext.hNvramMutex);

	BDBG_WRN(("[%d] Write %d @ %d", OSGetTaskID(), length, offset));

	#ifdef BCMNVRAM_HARDWARE_STUB
	{
		/* If we're stubbing the h/w, update the shadow memory and get out */
		UBYTE *pucBuffer;
		pucBuffer = &(gNvramContext.pNvramBuffer[offset]);
		BKNI_Memcpy(pucBuffer, nvram_data_p, length);
		return OK;
	}
	#endif

	ulPageSize = gNvramContext.pNvramConfig->uNvramPageSize;
	ulPageNum = (offset / ulPageSize);
	ulPageOffset = (offset % ulPageSize);

	/* Initialize our PageNum. We may be updating multiple pages */
	while (length > 0) {
		BERR_Code rc;

		wAddr = (ulPageNum >> 2) & 0x7F;
		wAddr <<= 8;
		wAddr |= ((ulPageNum & 0x03) << 6) | (ulPageOffset & 0x3F);

		if ((ulPageOffset + length) > ulPageSize) {
			ulWriteSize = ulPageSize - ulPageOffset;
		} else {
			ulWriteSize = length;
		}

		rc = NEXUS_I2c_WriteA16(gNvramContext.hI2c,
							   gNvramContext.pNvramConfig->uI2cAddress,
							   wAddr,
							   nvram_data_p,
							   ulWriteSize);
		/* Allow the write cycle to complete. Since this is function is
		   re-entrant, make sure our settle time is inside the mutex.
		*/
		if (rc == BERR_SUCCESS) {
			if (gNvramContext.pNvramConfig->uWriteSettleTimeMs > SLEEP_NOT_DELAY_THRESHOLD) {
				BKNI_Sleep(gNvramContext.pNvramConfig->uWriteSettleTimeMs);
			} else {
				BKNI_Delay(gNvramContext.pNvramConfig->uWriteSettleTimeMs * 1000);
			}
		}

		if (rc != BERR_SUCCESS) {
			status = NVRAM_WRITE_FAIL;
			BDBG_ERR(("[HDIWriteNvram] NEXUS_I2c_WriteA16 Error!!"));
			break;
		}

		/* Keep the our NVRAM cache in sync. Only update it when we've
		   successfully written to the NVRAM device.
		*/
		status = BCMNVRAM_P_CheckPageCache(ulPageNum, ulPageNum, ulPageSize);
		{
			UBYTE *pData;
			if (status == OK) {
				pData = &(gNvramContext.pNvramBuffer[offset]);
				BKNI_Memcpy(pData, nvram_data_p, ulWriteSize);
				offset += ulWriteSize;
			}
		}

		/* Bytes are only dumped when debugging is turned on */
		BCMNVRAM_P_PrintBytes(nvram_data_p, ulWriteSize);

		nvram_data_p += ulWriteSize;
		length -= ulWriteSize;
		ulPageNum++;
		ulPageOffset = 0;
	}

	BKNI_ReleaseMutex(gNvramContext.hNvramMutex);


	return status;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS
BCMNVRAM_P_ReadNvram(ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
	UBYTE ulPageOffset;
	ULONG ulPageSize;
	USHORT wAddr;
	USHORT ulPageNum;
	USHORT ulReadSize;
	BERR_Code rc;
	HDI_STATUS status = OK;

	ulPageSize = gNvramContext.pNvramConfig->uNvramPageSize;
	ulPageNum = offset/ulPageSize;
	ulPageOffset = offset%ulPageSize;

	while (length > 0) {
		wAddr = (ulPageNum >> 2) & 0x7F;
		wAddr <<= 8;
		wAddr |= ((ulPageNum & 0x03) << 6) | (ulPageOffset & 0x3F);

		if((ulPageOffset + length) > ulPageSize) {
			ulReadSize = ulPageSize - ulPageOffset;
		} else {
			ulReadSize = length;
		}

		rc = NEXUS_I2c_ReadA16(gNvramContext.hI2c,
							  gNvramContext.pNvramConfig->uI2cAddress,
							  wAddr,
							  nvram_data_p,
							  ulReadSize);

		/* Since this is function is re-entrant, make sure our settle time
		   is inside the mutex.
		*/
		if (rc == BERR_SUCCESS) {
			if (gNvramContext.pNvramConfig->uReadSettleTimeMs > SLEEP_NOT_DELAY_THRESHOLD) {
				BKNI_Sleep(gNvramContext.pNvramConfig->uReadSettleTimeMs);
			} else {
				BKNI_Delay(gNvramContext.pNvramConfig->uReadSettleTimeMs * 1000);
			}
		}

		if (rc != BERR_SUCCESS) {
			status = NOT_OK;
			BDBG_ERR(("[HDIReadNvram] NEXUS_I2c_ReadA16 Error!!"));
			break;
		}
		nvram_data_p += ulReadSize;
		length -= ulReadSize;
		ulPageNum++ ;
		ulPageOffset = 0;
	}

	return status;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS
BCMNVRAM_P_CheckPageCache(ULONG ulFirstPageNum, ULONG ulLastPageNum, ULONG ulPageSize)
{
	int i;
	HDI_STATUS status;

	/* If the page isn't cached, do it now */
	status = OK;
	for (i = ulFirstPageNum; i <= ulLastPageNum; i++) {
		/* If the page isn't cached, do it now */
		if (gNvramContext.bPageIsCached[i] == FALSE) {
			ULONG ulOffset = i * ulPageSize;
			UBYTE * pData = &(gNvramContext.pNvramBuffer[ulOffset]);
			BDBG_MSG(("Load Page %d", i));
			status = BCMNVRAM_P_ReadNvram(ulOffset, ulPageSize, pData);
			if (status != OK) {
				BDBG_ERR(("Failed to read page %d", i));
				break;
			}
			gNvramContext.bPageIsCached[i] = TRUE;
		}
	}


	return status;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS
BCMNVRAM_P_PrintBytes(UBYTE * pBuffer, ULONG uNumBytes)
{
#ifdef BCMNVRAM_PRINT_BYTES
	ULONG i;

	for (i = 0; i < uNumBytes; i++) {
		BKNI_Printf("%02x ", pBuffer[i]);
		if (((i+1) % 8) == 0) {
			BKNI_Printf(" ");
		}
		if (((i+1) % 32) == 0) {
			BKNI_Printf("\n");
		}
	}
	if ((i % 32) != 0) {
		BKNI_Printf("\n");
	}
#endif

	return OK;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS
BCMNVRAM_P_ClearNvram(UBYTE *pBuffer, ULONG uSize, UBYTE uValue)
{
	int i;
	HDI_STATUS status = OK;

	BDBG_ERR(("Clearing NVRAM to %02x", uValue));
	/* Fill our NVRAM cache */
	BKNI_Memset(pBuffer, uValue, uSize);

	/* Mark all pages as cached -- no need to reload each page after
	   it has been written
	*/
	for (i = 0; i < BCMNVRAM_MAX_PAGES; i++) {
		gNvramContext.bPageIsCached[i] = TRUE;
	}

	/* Update the NVRAM with our initialization value */
	status = HDIWriteNvram(0, uSize, pBuffer);
	if (status != OK) {
		BDBG_ERR(("Failed to clear NVRAM"));
	}

	BDBG_ERR(("NVRAM Cleared"));

	return status;
}
