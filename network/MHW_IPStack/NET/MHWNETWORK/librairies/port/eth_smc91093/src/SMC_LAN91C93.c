/* 
**  MODIFICATION : 26 Avril 2006 (14:24) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : ethernet driver for SMSC91093
*/

#include <port/Ethernet_Interface.h>
#include <port/cpu_use_calculation.h>

#define ETHERNET_PORT_COUNT 1
#define ETH_NAME_LEN 64
typedef struct {
  char                                 name[ETH_NAME_LEN];
  eth_get_free_frame_callback_t        get_free_frame_cb;
  eth_filled_frame_delivery_callback_t frame_delivery_cb;
  eth_id_t                             id;
} EthernetDriver;

/*-----------------------------------------------------------------------------
Published-scope function definitions.
*/
static long SMSC_Init (unsigned char *mac_addr);
static void SMC_Terminate(void);
/* Send a packet.  Driver must have been initialised. */
static long SMC_Send(const unsigned char* const packet, unsigned short length);

#if (defined (ST20TP4) || defined (ST20TP4_2X))
/*
BEGIN COPYRIGHT NOTICE
(c) NDS 2004
END COPYRIGHT NOTICE
*/
typedef int BOOL;
/*
Implementation for the SMsC LAN91C93 Ethernet Driver.
*/
#include <stapi/stddefs.h>
/* Infrastructure headers. */
#include "Configuration.h"

/* Interface header. */
#include "SMC_LAN91C93.h"

#include <stapi/stpio.h>
#include <stapi/sti5517.h>
#include <stapi/stsys.h>

/* ANSI headers. */
#include <stdio.h>
#include <string.h>

EthernetDriver driver_list [ETHERNET_PORT_COUNT] = {
  {
  "SMSC91093",
  NULL,
  NULL,
 }
};

/*-----------------------------------------------------------------------------
File-scope manifest constant definitions.
*/

#define PRV_CHIP_HEADER_SIZE            6           /* Status, count, last data byte, control. */
#define PRV_HARDWARE_RESET_DURATION     100         /* Length of time that reset should be asserted. */
#define PRV_POST_RESET_DURATION         30000       /* Length of time to wait following reset. */
#define PRV_MMU_PAGES_RESERVED          6           /* One packet. */
#define PRV_MMU_PAGE_SIZE               256         /* In bytes. */
#define PRV_INTERRUPT_NUMBER            EXTERNAL_2_INTERRUPT
#define PRV_INTERRUPT_LEVEL             1
#define PRV_DATA_SIZE_MAX               1514
#define PRV_CHIP_ID                     2           /* ID=2: LAN91C93I. */
#define PRV_CHIP_REVISION               0
#define PRV_NO_BANK                     -1


/*-----------------------------------------------------------------------------
File-scope type definitions.
*/

typedef struct PRV_Driver_tag
{
    unsigned char   bInitialised;

    /* Source address (MAC). */
    unsigned char   abySourceAddress[6];

    /* Send and Receive callbacks.  Invoked when a packet has been successfully
       transmitted or received.  The callbacks occur in the context of the driver's
       interrupt handler, meaning the function should return as soon as possible. */
    void (*pfSendCallback)(void);
    void (*pfReceiveCallback)(const unsigned char* const kpkbyData, unsigned short uiDataLength);

    /* Driver statistics. */
    unsigned long uiTransmitUnderrunCount;
    unsigned long uiExcessiveDeferralCount;
    unsigned long uiLostCarrierCount;
    unsigned long uiTransmitDeferredCount;
    unsigned long ui16CollisionsCount;
    unsigned long uiMultipleCollisionCount;
    unsigned long uiSingleCollisionCount;
    unsigned long uiAlignmentErrorCount;
    unsigned long uiBadCRCCount;
    unsigned long uiTooLongCount;
    unsigned long uiTooShortCount;
    unsigned long uiUnknownInterruptCount;
    unsigned long uiSendRequestCount;
    unsigned long uiSendSucceededCount;
    unsigned long uiReceiveSucceededCount;
    unsigned long uiReceiveFailedCount;
    unsigned long uiRxLackOfMemory;

    STPIO_Handle_t  hSTPIO_Reset;
} PRV_DriverT;


/*-----------------------------------------------------------------------------
File-scope variable definitions.
*/

static PRV_DriverT  sgtDriver = {0};

extern void MhwTraces (int type, const char* msg, ...);

/*-----------------------------------------------------------------------------
File-scope function prototypes.
*/
static long PRV_Initialise(const SMC_InitialiseT* const kpktInitialise);
static void PRV_ConfigureChip(const unsigned char* const kpkbySourceAddress);
static void PRV_Delay(clock_t tDelay);
static void PRV_InstallInterruptHandler(void);
static void PRV_InterruptHandler(void* pvParams);
static unsigned char PRV_Read_8(short iBank, unsigned long uiAddress);
static unsigned short PRV_Read_16(short iBank, unsigned long uiAddress);
static void PRV_ReceiveHandler(void);
static void PRV_ResetChip(void);
static void PRV_TransmitHandler(void);
static void PRV_UninstallInterruptHandler(void);
static void PRV_VerifyBankAndRevision(void);
/*  static void PRV_WaitUntilLinkEstablished(void); */
static void PRV_Write_8(short iBank, unsigned char uiValue, unsigned long uiAddress);
static void PRV_Write_16(short iBank, unsigned short uiValue, unsigned long uiAddress);

/**
 * Init the SMSC
 */
long SMSC_Init (unsigned char *mac_addr) {
  SMC_InitialiseT init_args = {0};

  MhwTraces(1, "\nSMSC_Init call ...\n");

  /* Configure Ethernet controller to use software MAC address. */
  memcpy(&init_args.abySourceAddress, mac_addr, 6);

  /* Register send and receive notification functions. */
  init_args.pfSendCallback      = NULL;
  init_args.pfReceiveCallback   = NULL;

  /* Initialise / configure the Ethernet controller. */
  return PRV_Initialise(&init_args);
}

/*---------------------------------------------------------------------------*/

long SMC_Send(const unsigned char* const kpkbyData, unsigned short uiDataLength)
{
    unsigned short uiPacketLength;

    /* Preconditions. */
    SMC_ASSERT(sgtDriver.bInitialised);
    SMC_ASSERT(kpkbyData != NULL);
    SMC_ASSERT(uiDataLength > 0);
    SMC_ASSERT(uiDataLength <= PRV_DATA_SIZE_MAX);

    sgtDriver.uiSendRequestCount++;

    /* Allocate memory for packet. */
    {
        unsigned char  uiIST;
        unsigned char  uiPageCount;

        /* Determine amount required (data + chip header). */
        /* NOTE: The following calculation gives us one too many if the data
                 length is odd - but we're relying on the chip to ignore the LSB. */
        uiPacketLength = uiDataLength + PRV_CHIP_HEADER_SIZE;
        uiPageCount = uiPacketLength / PRV_MMU_PAGE_SIZE;

        /* Request allocation. */
        PRV_Write_8(2, SMC_MSK_ALLOCATE | uiPageCount, SMC_REG_MMUCR);

        /* Wait until allocated. */
        /* ISSUE: Allocation is assumed to work - as synchronisation is performed
                  by the upper layer.  If it wasn't, we'd need to deal with a
                  potential allocation failure here. */
        do {
            uiIST = PRV_Read_8(2, SMC_REG_IST);
        }
        while ((uiIST & SMC_MSK_ALLOCINT) == 0);
    }

    /* Write packet. */
    {
        unsigned short uiIndex;
        unsigned short uiLastWord;

        unsigned char  uiPacket;

        /* Select allocated packet so we can write into it. */
        uiPacket = PRV_Read_8(2, SMC_REG_ARR);
        PRV_Write_8(2, uiPacket, SMC_REG_PNR);

        /* Point to start of packet. */
        PRV_Write_16(2, SMC_MSK_AUTOINCR | 0, SMC_REG_PTR);

        /* Status word and byte count. */
        PRV_Write_16(2, 0, SMC_REG_DATA1);
        PRV_Write_16(2, uiPacketLength, SMC_REG_DATA1);

        /* Payload. */
        /* NOTE: We mask the LSB from the data length because we deal with that
                 separately. */
        for (uiIndex = 0; uiIndex < (uiDataLength & 0xFFFE); uiIndex += 2)
        {
            PRV_Write_16(2, (kpkbyData[uiIndex + 1] << 8) | kpkbyData[uiIndex], SMC_REG_DATA1);
        }

        /* Control byte and last data byte (if there is one). */
        uiLastWord = 0;
        if (uiDataLength & 0x0001)
        {
            /* Data length is odd.  Extract last data byte. */
            uiLastWord = (SMC_MSK_ODD << 8) | kpkbyData[uiIndex];
        }
        PRV_Write_16(2, uiLastWord, SMC_REG_DATA1);
    }

    /* Enqueue packet for transmission. */
    PRV_Write_8(2, SMC_MSK_ENQUEUE, SMC_REG_MMUCR);

    return SMC_RETURN_OK;
}

/*---------------------------------------------------------------------------*/

void SMC_Terminate(void)
{
    ST_ErrorCode_t  tSTAPI_ErrorCode;

    /* Preconditions. */
    SMC_ASSERT(sgtDriver.bInitialised);

    /* Close the PIO driver. */
    tSTAPI_ErrorCode = STPIO_Close(sgtDriver.hSTPIO_Reset);
    SMC_ASSERT(tSTAPI_ErrorCode == ST_NO_ERROR);

    PRV_UninstallInterruptHandler();

    sgtDriver.bInitialised = SMC_FALSE;
}


/*-----------------------------------------------------------------------------
File-scope function definitions.
*/

static long PRV_Initialise(const SMC_InitialiseT* const kpktInitialise)
{
    /* Preconditions. */
  if (!((!sgtDriver.bInitialised)
		&& (kpktInitialise != NULL)
/*  		&& (kpktInitialise->pfSendCallback != NULL) */
/*  		&& (kpktInitialise->pfReceiveCallback != NULL) */
		))
	return -1;
/*   sgtDriver.pre_allocated = 0; */
    /* Reset statistics. */
    sgtDriver.uiTransmitUnderrunCount  = 0;
    sgtDriver.uiExcessiveDeferralCount = 0;
    sgtDriver.uiLostCarrierCount       = 0;
    sgtDriver.uiTransmitDeferredCount  = 0;
    sgtDriver.ui16CollisionsCount      = 0;
    sgtDriver.uiMultipleCollisionCount = 0;
    sgtDriver.uiSingleCollisionCount   = 0;
    sgtDriver.uiAlignmentErrorCount    = 0;
    sgtDriver.uiBadCRCCount            = 0;
    sgtDriver.uiTooLongCount           = 0;
    sgtDriver.uiTooShortCount          = 0;
    sgtDriver.uiUnknownInterruptCount  = 0;
    sgtDriver.uiSendRequestCount       = 0;
    sgtDriver.uiSendSucceededCount     = 0;
    sgtDriver.uiReceiveSucceededCount  = 0;
    sgtDriver.uiReceiveFailedCount     = 0;
    sgtDriver.uiRxLackOfMemory         = 0;
    /* Assign send and receive callbacks. */
    sgtDriver.pfSendCallback = kpktInitialise->pfSendCallback;
    sgtDriver.pfReceiveCallback = kpktInitialise->pfReceiveCallback;

    PRV_InstallInterruptHandler();
    PRV_ResetChip();
    PRV_ConfigureChip(kpktInitialise->abySourceAddress);
    PRV_VerifyBankAndRevision();
    /*PRV_WaitUntilLinkEstablished();*/

    sgtDriver.bInitialised = SMC_TRUE;

    return 0;
}

static void PRV_ConfigureChip(const unsigned char* const kpkbySourceAddress)
{
    /* Preconditions. */
    SMC_ASSERT(kpkbySourceAddress != NULL);

    /* Enable interrupts and 16-bit addressing. */
    PRV_Write_16(1, SMC_MSK_16BIT, SMC_REG_CR);

    /* Set hardware source address.  This is used to determine whether incoming
       unicast/multicast packets should be rejected. */
    PRV_Write_8(1, kpkbySourceAddress[0], SMC_REG_IAR0);
    PRV_Write_8(1, kpkbySourceAddress[1], SMC_REG_IAR1);
    PRV_Write_8(1, kpkbySourceAddress[2], SMC_REG_IAR2);
    PRV_Write_8(1, kpkbySourceAddress[3], SMC_REG_IAR3);
    PRV_Write_8(1, kpkbySourceAddress[4], SMC_REG_IAR4);
    PRV_Write_8(1, kpkbySourceAddress[5], SMC_REG_IAR5);

    /* Partition chip's buffer memory to set aside memory for a minimum of one
       transmitted packet.  This means incoming packets will not result in a
       send operation failure (as long as the client synchronises the send). */
    PRV_Write_16(0, PRV_MMU_PAGES_RESERVED, SMC_REG_MCR);
#ifdef _START_STOP_
    /* Report transmitting errors. */
    PRV_Write_16(1, SMC_MSK_TEENABLE, SMC_REG_CTR);

    /* Enable transmit and receive interrupts. */
    /* TODO: Check this works. */
    PRV_Write_16(2, (SMC_MSK_TXINT | SMC_MSK_RXINT) << 8, SMC_REG_IST);

    /* Enable transmission and reception. */
    /* NOTE: Padding must be enabled for short packets (< 64 bytes) to be sent. */
    /* NOTE: The CRC will be stripped from incoming packets. */
    PRV_Write_16(0, SMC_MSK_TXENA | SMC_MSK_PADEN, SMC_REG_TCR);
    PRV_Write_16(0, SMC_MSK_RXENA | SMC_MSK_STRIPCRC, SMC_REG_RCR);
#endif
}

/*---------------------------------------------------------------------------*/

static void PRV_Delay(clock_t tDelay)
{
    /* Preconditions. */
    SMC_ASSERT(tDelay > 0);

    task_delay(tDelay);
}

/*---------------------------------------------------------------------------*/

static void PRV_InstallInterruptHandler(void)
{
    unsigned char   bError;
    
    /* Install handler used to catch send, receive, and error interrupts. */
    bError = interrupt_install(PRV_INTERRUPT_NUMBER,
                               PRV_INTERRUPT_LEVEL,
                               PRV_InterruptHandler,
                               NULL);
    SMC_ASSERT(!bError);
}

/*---------------------------------------------------------------------------*/
#ifdef CPU_USE_CALCULATION
int in_interrupt = 0;
#endif /* CPU_USE_CALCULATION */

static void PRV_InterruptHandler(void* pvParams)
{
    unsigned short uiBSR;
    unsigned short uiPTR;
    unsigned short uiMSK;

    unsigned char  uiIST;
    unsigned char  uiPNR;

#ifdef CPU_USE_CALCULATION
	in_interrupt = 1;
#endif /* CPU_USE_CALCULATION */
/* 	CPU_USE_ADD_TICKS_IT(); */
    /* Save registers. */
    uiBSR = PRV_Read_16(PRV_NO_BANK, SMC_REG_BSR);
    uiPTR = PRV_Read_16(2, SMC_REG_PTR);
    uiPNR = PRV_Read_8(2, SMC_REG_PNR);

    /* Mask interrupts. */
    uiMSK = PRV_Read_16(2, SMC_REG_IST);
    /* NOTE: We cannot use PRV_Write_8 here as that would reset the IST flags. */
    PRV_Write_16(2, 0, SMC_REG_IST);

    /* Determine reason for interrupt. */
    uiIST = uiMSK & 0x00FF;
    if (uiIST & SMC_MSK_TXINT)
    {
        PRV_TransmitHandler();  /* Packet transmit completed. */
    }
    else if (uiIST & SMC_MSK_RXINT)
    {
        PRV_ReceiveHandler();   /* Packet was received. */
    }
    else
    {
        sgtDriver.uiUnknownInterruptCount++;
    }

    /* Unmask interrupts. */
    PRV_Write_16(2, uiMSK & 0xFF00, SMC_REG_IST);

    /* Restore registers. */
    PRV_Write_8(2, uiPNR, SMC_REG_PNR);
    PRV_Write_16(2, uiPTR, SMC_REG_PTR);
    PRV_Write_16(PRV_NO_BANK, uiBSR, SMC_REG_BSR);
/* 	CPU_USE_GET_TICKS_IT(); */
#ifdef CPU_USE_CALCULATION
	in_interrupt = 0;
#endif /* CPU_USE_CALCULATION */
}

/*---------------------------------------------------------------------------*/

static unsigned char PRV_Read_8(short iBank, unsigned long uiAddress)
{
    unsigned char  uiValue;

    /* Preconditions. */
    SMC_ASSERT(iBank < 4);
    SMC_ASSERT(uiAddress != 0);

    /* Select bank. */
    if (iBank != PRV_NO_BANK)
    {
        STSYS_WriteRegDev16LE(SMC_REG_BSR, iBank);
    }
    
    /* Read from register. */
    uiValue = STSYS_ReadRegDev8(uiAddress);

    return uiValue;
}

/*---------------------------------------------------------------------------*/

static unsigned short PRV_Read_16(short iBank, unsigned long uiAddress)
{
    unsigned short uiValue;

    /* Preconditions. */
    SMC_ASSERT(iBank < 4);
    SMC_ASSERT(uiAddress != 0);

    /* Select bank. */
    if (iBank != PRV_NO_BANK)
    {
        STSYS_WriteRegDev16LE(SMC_REG_BSR, iBank);
    }
    
    /* Read from register. */
    uiValue = STSYS_ReadRegDev16LE(uiAddress);

    return uiValue;
}

/*---------------------------------------------------------------------------*/

static void PRV_ReceiveHandler(void) {
  unsigned short uiStatusWord;
  unsigned char  uiPacket;

    /* Select packet. */
    uiPacket = PRV_Read_16(2, SMC_REG_FIFO) >> 8;
    /* If RX FIFO is empty, we shouldn't be here. */
    SMC_ASSERT((uiPacket & SMC_MSK_REMPTY) == 0);

    /* Read status word. */
    PRV_Write_16(2, SMC_MSK_RX | SMC_MSK_AUTOINCR | SMC_MSK_READ | 0, SMC_REG_PTR);
    uiStatusWord = PRV_Read_16(2, SMC_REG_DATA1);

    /* Determine packet receive status. */
    if (uiStatusWord & (SMC_MSK_ALGNERR | SMC_MSK_BADCRC | SMC_MSK_TOOLNG | SMC_MSK_TOOSHORT)) {
        sgtDriver.uiReceiveFailedCount++;

        /* Bad packet received.  Determine problem with it. */
        if (uiStatusWord & SMC_MSK_ALGNERR)
            sgtDriver.uiAlignmentErrorCount++;
        if (uiStatusWord & SMC_MSK_BADCRC)
            sgtDriver.uiBadCRCCount++;
        if (uiStatusWord & SMC_MSK_TOOLNG)
            sgtDriver.uiTooLongCount++;
        if (uiStatusWord & SMC_MSK_TOOSHORT)
            sgtDriver.uiTooShortCount++;

        /* Remove and release packet. */
        PRV_Write_8(2, SMC_MSK_REMOVE, SMC_REG_MMUCR);
    } else {
        unsigned short uiByteCount;
        unsigned short uiDataLength;
        unsigned short uiDataWord;
        unsigned short uiIndex;
		char *rx_frame;
		unsigned int *frame_length;

		rx_frame = driver_list [0].get_free_frame_cb (driver_list [0].id);
		if (rx_frame == 0) { /* no memory to store received frame. drop it :-(( */
		  sgtDriver.uiRxLackOfMemory++;
		  /* Remove and release packet. */
		  PRV_Write_8(2, SMC_MSK_REMOVE, SMC_REG_MMUCR);
		  return;
		}

        /* Read byte count (total length of packet including chip header). */
        uiByteCount = PRV_Read_16(2, SMC_REG_DATA1) & 0x07FF;

        /* Determine amount of data up to (but not including the last word).  The
           last word contains the control byte and last data byte (if the data
           length is odd. */
        uiDataLength = uiByteCount - 6;

        /* Payload. */
        /* NOTE: The data length retrieved from the chip header will always be
                 reported as even.  Odd lengths are indicated by a bit in the
                 control byte being set. */

		frame_length = (unsigned int*)rx_frame; /* to store frame length*/

        for (uiIndex = 4; uiIndex < uiDataLength + 4; uiIndex += 2) {
            uiDataWord = PRV_Read_16(2, SMC_REG_DATA1);
            rx_frame [uiIndex]     = uiDataWord & 0x00FF;
            rx_frame [uiIndex + 1] = uiDataWord >> 8;
        }

        /* Read last word (data byte and control byte). */
        uiDataWord = PRV_Read_16(2, SMC_REG_DATA1);

        /* Write last data byte (if valid). */
        if ((uiDataWord >> 8) & SMC_MSK_ODD)
        {
            rx_frame [uiIndex++] = uiDataWord & 0x00FF;
            uiDataLength++;
        }
		*frame_length = (unsigned int)uiDataLength;
        sgtDriver.uiReceiveSucceededCount++;

        /* Remove and release packet, then invoke callback. */
        PRV_Write_8(2, SMC_MSK_REMOVE, SMC_REG_MMUCR);
 		driver_list [0].frame_delivery_cb (driver_list [0].id, rx_frame);
    }

    /* NOTE: No interrupt acknowledge required.  Receive interrupt bit in IST
             will remain set until RX FIFO is empty. */
}

/*---------------------------------------------------------------------------*/

static void PRV_ResetChip(void)
{
    ST_ErrorCode_t  tSTAPI_ErrorCode;
    STPIO_OpenParams_t  tSTPIO_OpenParams;

    /* Open PIO1 to control the RESET_ETH line. */

    tSTPIO_OpenParams.ReservedBits = PIO_BIT_1;
    tSTPIO_OpenParams.BitConfigure[0] = STPIO_BIT_NOT_SPECIFIED;
    tSTPIO_OpenParams.BitConfigure[1] = STPIO_BIT_OUTPUT;
    tSTPIO_OpenParams.BitConfigure[2] = STPIO_BIT_NOT_SPECIFIED;
    tSTPIO_OpenParams.BitConfigure[3] = STPIO_BIT_NOT_SPECIFIED;
    tSTPIO_OpenParams.BitConfigure[4] = STPIO_BIT_NOT_SPECIFIED;
    tSTPIO_OpenParams.BitConfigure[5] = STPIO_BIT_NOT_SPECIFIED;
    tSTPIO_OpenParams.BitConfigure[6] = STPIO_BIT_NOT_SPECIFIED;
    tSTPIO_OpenParams.BitConfigure[7] = STPIO_BIT_NOT_SPECIFIED;
    tSTPIO_OpenParams.IntHandler = NULL;

    tSTAPI_ErrorCode = STPIO_Open("PIO1",/*STAPI_PIO_1_DEVICE*/
                                  &tSTPIO_OpenParams,
                                  &sgtDriver.hSTPIO_Reset);
    SMC_ASSERT(tSTAPI_ErrorCode == ST_NO_ERROR);

    /* Reset the Ethernet chip. */

    /* Set PIO11 (RESET_FE) high: reset. */
    tSTAPI_ErrorCode = STPIO_Set(sgtDriver.hSTPIO_Reset, PIO_BIT_1);
    SMC_ASSERT(tSTAPI_ErrorCode == ST_NO_ERROR);

    /* There must be a delay of at least 100ns for the reset to be detected. */
    PRV_Delay(PRV_HARDWARE_RESET_DURATION);

    /* Set PIO11 (RESET_FE) low: no reset. */
    tSTAPI_ErrorCode = STPIO_Clear(sgtDriver.hSTPIO_Reset, PIO_BIT_1);
    SMC_ASSERT(tSTAPI_ErrorCode == ST_NO_ERROR);

    /* Allow time for the connected device to detect the link. */
    /* NOTE: This is more important on PC-based systems, because it seems to
             take Windows several seconds to detect the link. */
    PRV_Delay(PRV_POST_RESET_DURATION);
}

/*---------------------------------------------------------------------------*/

static void PRV_TransmitHandler(void)
{
    unsigned short uiStatusWord;
    unsigned char  uiPacket;

    /* Select packet. */
    uiPacket = PRV_Read_16(2, SMC_REG_FIFO) & 0x00FF;
    /* If TX completion FIFO is empty, we shouldn't be here. */
    SMC_ASSERT((uiPacket & SMC_MSK_TEMPTY) == 0);
    PRV_Write_16(2, uiPacket, SMC_REG_PNR);

    /* Read status word. */
    PRV_Write_16(2, SMC_MSK_AUTOINCR | SMC_MSK_READ | 0, SMC_REG_PTR);
    uiStatusWord = PRV_Read_16(2, SMC_REG_DATA1);

    /* Determine packet transmit status. */
    if (uiStatusWord & SMC_MSK_TXSUC)
    {
        sgtDriver.uiSendSucceededCount++;

        /* Packet transmitted.  Release and invoke callback. */
        PRV_Write_16(2, SMC_MSK_RELEASE, SMC_REG_MMUCR);
/*          sgtDriver.pfSendCallback(); */
    }
    else
    {
        unsigned short uiTCR;

        /* Packet not transmitted.  Determine why. */
        if (uiStatusWord & SMC_MSK_TXUNRN)
            sgtDriver.uiTransmitUnderrunCount++;
        if (uiStatusWord & SMC_MSK_EXCDEF)
            sgtDriver.uiExcessiveDeferralCount++;
        if (uiStatusWord & SMC_MSK_LOSTCARR)
            sgtDriver.uiLostCarrierCount++;
        if (uiStatusWord & SMC_MSK_TXDEFR)
            sgtDriver.uiTransmitDeferredCount++;
        if (uiStatusWord & SMC_MSK_16COL)
            sgtDriver.ui16CollisionsCount++;
        if (uiStatusWord & SMC_MSK_MULCOL)
            sgtDriver.uiMultipleCollisionCount++;
        if (uiStatusWord & SMC_MSK_SNGLCOL)
            sgtDriver.uiSingleCollisionCount++;

        /* Enqueue packet for another attempt, and enable transmitter (which is
           automatically disabled following an error). */
        PRV_Write_8(2, SMC_MSK_ENQUEUE, SMC_REG_MMUCR);
        uiTCR = PRV_Read_16(0, SMC_REG_TCR);
        PRV_Write_16(0, uiTCR | SMC_MSK_TXENA, SMC_REG_TCR);
    }

    /* Acknowledge interrupt. */
    PRV_Write_8(2, SMC_MSK_TXINT, SMC_REG_ACK);
}

/*---------------------------------------------------------------------------*/

static void PRV_UninstallInterruptHandler(void)
{
    unsigned char  bError;

    bError = interrupt_uninstall(PRV_INTERRUPT_NUMBER, PRV_INTERRUPT_LEVEL);
    SMC_ASSERT(!bError);
}

/*---------------------------------------------------------------------------*/

static void PRV_VerifyBankAndRevision(void)
{
    unsigned short uiBSR;
    unsigned short uiREV;

    /* Use upper word of bank select register to verify that we're able to
       communicate with the chip. */
    uiBSR = PRV_Read_16(PRV_NO_BANK, SMC_REG_BSR);
    SMC_ASSERT((uiBSR & 0xFF00) == 0x3300);

    /* Verify chip ID and revision. */
    uiREV = PRV_Read_16(3, SMC_REG_REV) & 0x00FF;
    SMC_ASSERT((uiREV >> 4) == PRV_CHIP_ID);
    SMC_ASSERT((uiREV & 0x000F) == PRV_CHIP_REVISION);
}

/*---------------------------------------------------------------------------*/

/*  static void PRV_WaitUntilLinkEstablished(void) */
/*  { */
/*      unsigned short uiEPHSR; */

    /* Wait until the link test succeeds. */
/*      do */
/*      { */
/*          uiEPHSR = PRV_Read_16(0, SMC_REG_EPHSR); */
/*      } */
/*      while ((uiEPHSR & SMC_MSK_LINKOK) == 0); */
/*  } */

/*---------------------------------------------------------------------------*/

static void PRV_Write_8(short iBank, unsigned char uiValue, unsigned long uiAddress)
{
    unsigned short uiWord;

    /* Preconditions. */
    SMC_ASSERT(iBank < 4);
    SMC_ASSERT(uiAddress != 0);

    /* Read word containing the byte we're interested in. */
    uiWord = PRV_Read_16(iBank, uiAddress & 0xFFFFFFFE);

    /* Modify appropriate byte of word and write back. */
    if (uiAddress & 0x00000001)
    {
        uiWord = (uiWord & 0x00FF) | (uiValue << 8);
    }
    else
    {
        uiWord = (uiWord & 0xFF00) | uiValue;
    }
    PRV_Write_16(iBank, uiWord, uiAddress & 0xFFFFFFFE);
}

/*---------------------------------------------------------------------------*/

static void PRV_Write_16(short iBank, unsigned short uiValue, unsigned long uiAddress)
{
    /* Preconditions. */
    SMC_ASSERT(iBank < 4);
    SMC_ASSERT(uiAddress != 0);

    /* Select bank. */
    if (iBank != PRV_NO_BANK)
    {
        STSYS_WriteRegDev16LE(SMC_REG_BSR, iBank);
    }
    
    /* Write to register. */
    STSYS_WriteRegDev16LE(uiAddress, uiValue);
}

#else

#ifndef NULL
#define NULL 0
#endif

/**
 * Init the SMSC
 */
long SMSC_Init (unsigned char *mac_addr) {

  return -1;
}

/*---------------------------------------------------------------------------*/

long SMC_Send(const unsigned char* const kpkbyData, unsigned short uiDataLength)
{
    return -1;
}

/*---------------------------------------------------------------------------*/

void SMC_Terminate(void)
{
}

EthernetDriver driver_list [ETHERNET_PORT_COUNT] = {
  {
  "NO-NAME",
  NULL,
  NULL,
  NULL
 }
};


#endif

/**
 * retrieve the list of ethernet interfaces on this STB
 */
void  eth_list_ids( int  *p_count,  eth_id_t  *p_ids ) {
  *p_count = 1;
  *p_ids = driver_list [0].id = (eth_id_t)(driver_list);
}

/**
 * initialize a given ethernet interface. note that frames will not be
 * received/sent until a call the 'eth_start_top' is done, with parameter
 * 'start' to 1
 */
int  eth_init( eth_id_t                id,
                const unsigned char*    unique_mac_address,
                eth_get_free_frame_callback_t get_free_frame_cb,
				eth_filled_frame_delivery_callback_t frame_delivery_cb) {
  long error;
  driver_list [0].get_free_frame_cb = get_free_frame_cb;
  driver_list [0].frame_delivery_cb = frame_delivery_cb;
  error = SMSC_Init ((unsigned char*)unique_mac_address);
  return error;
}

/**
 * start/stop a given ethernet interface. 'start' is a boolean that can
 * only take values 0 and 1.
 */
void  eth_start_stop( eth_id_t  id, int  start ) {
  (void)id;
  if (start == 1) {
    /* Enable transmit and receive interrupts. */
    /* TODO: Check this works. */
    PRV_Write_16(2, (SMC_MSK_TXINT | SMC_MSK_RXINT) << 8, SMC_REG_IST);

    /* Enable transmission and reception. */
    /* NOTE: Padding must be enabled for short packets (< 64 bytes) to be sent. */
    /* NOTE: The CRC will be stripped from incoming packets. */
    PRV_Write_16(0, SMC_MSK_TXENA | SMC_MSK_PADEN, SMC_REG_TCR);
    PRV_Write_16(0, SMC_MSK_RXENA | SMC_MSK_STRIPCRC, SMC_REG_RCR);
  }
}


/**
 * send a given ethernet frame to the network. the driver SHALL overwrite
 * the source MAC address and the trailing 16-bit CRC which are part of
 * the frame
 */
void  eth_send_frame( eth_id_t              id,
                const unsigned char*  frame,
  unsigned int                frame_len ) {

  (void)id;
  SMC_Send(frame, frame_len);
}

/**
 * change/set an option for the interface, see below.
 * each option is identified by a unique integer, and carries an optional
 * pointer argument.
 *
 * returns 0 on success, or negative values in case of error
 */
int  eth_option( eth_id_t    id,
                 int         option_id,
  void*       option_arg ) {
  (void)id;
  (void)option_id;
  (void)option_arg;
}

/**
 * finalize a given ethernet interface.
 */
void  eth_done( eth_id_t   id ) {
  (void)id;
  SMC_Terminate();
}
