/*  
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: eth_skeleton.h,v 1.1 2005/10/31 16:34:28 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 01 Juillet 2005 (15:02) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

#ifndef _SMC_LAN91C93_H_
#define _SMC_LAN91C93_H_

/*-----------------------------------------------------------------------------
Published-scope manifest constant definitions.
*/

#define SMC_FALSE               (0==1)
#define SMC_TRUE                (!SMC_FALSE)

/* API return codes. */
#define SMC_RETURN_OK           0

#define SMC_ASSERT(c) if (c == 0) for(;;)

/*  #define SMC_ASSERT_FALSE        MLI_ASSERT(SMC_FALSE) */

/* Chip base address. */
#define SMC_BASE                0x60000300

/*---------------------------------------------------------------------------*/

/* Bank select register. */
#define SMC_REG_BSR             (SMC_BASE + 0x0E)

/* Control byte for transmitted/received packets. */
#define SMC_MSK_ODD             0x20                /* Data length is odd. */

/* Received packet status word. */
#define SMC_MSK_ALGNERR         0x8000              /* Packet has alignment error. */
#define SMC_MSK_BADCRC          0x2000              /* Packet has bad CRC. */
#define SMC_MSK_TOOLNG          0x0800              /* Packet is too long. */
#define SMC_MSK_TOOSHORT        0x0400              /* Packet is too short. */

/* Chip registers and masks: bank 0. */

/* Transmit control register. */
#define SMC_REG_TCR             (SMC_BASE + 0x00)
#define SMC_MSK_FDSE            0x8000              /* Full duplex switched Ethernet. */
#define SMC_MSK_FDUPLX          0x0800              /* Enable full-duplex operation. */
#define SMC_MSK_PADEN           0x0080              /* Pad TX frames < 64 bytes. */
#define SMC_MSK_TXENA           0x0001              /* Enable transmit. */

/* EPH status register. */
#define SMC_REG_EPHSR           (SMC_BASE + 0x02)
#define SMC_MSK_TXUNRN          0x8000              /* Transmit underrun. */
#define SMC_MSK_LINKOK          0x4000              /* State of 10-BaseT integrity test. */
#define SMC_MSK_EXCDEF          0x0800              /* Excessive deferral. */
#define SMC_MSK_LOSTCARR        0x0400              /* Lost carrier. */
#define SMC_MSK_TXDEFR          0x0080              /* Transmit deferred. */
#define SMC_MSK_16COL           0x0010              /* 16 collisions detected. */
#define SMC_MSK_MULCOL          0x0004              /* Multiple collisions detected. */
#define SMC_MSK_SNGLCOL         0x0002              /* Single collision detected. */
#define SMC_MSK_TXSUC           0x0001              /* Last transmit was successful. */

/* Receive control register. */
#define SMC_REG_RCR             (SMC_BASE + 0x04)
#define SMC_MSK_STRIPCRC        0x0200              /* Strip CRC on received frames. */
#define SMC_MSK_RXENA           0x0100              /* Enable receive. */

/* Memory configuration register. */
#define SMC_REG_MCR             (SMC_BASE + 0x0A)


/* Chip registers and masks: bank 1. */

/* Configuration register. */
#define SMC_REG_CR              (SMC_BASE + 0x00)
#define SMC_MSK_16BIT           0x0080              /* Enable 16-bit mode. */

/* Individual address registers. */
#define SMC_REG_IAR0            (SMC_BASE + 0x04)
#define SMC_REG_IAR1            (SMC_BASE + 0x05)
#define SMC_REG_IAR2            (SMC_BASE + 0x06)
#define SMC_REG_IAR3            (SMC_BASE + 0x07)
#define SMC_REG_IAR4            (SMC_BASE + 0x08)
#define SMC_REG_IAR5            (SMC_BASE + 0x09)

/* Control register. */
#define SMC_REG_CTR             (SMC_BASE + 0x0C)
#define SMC_MSK_TEENABLE        0x0020              /* Enable transmit errors. */


/* Chip registers and masks: bank 2. */

/* Command register (MMU). */
#define SMC_REG_MMUCR           (SMC_BASE + 0x00)
#define SMC_MSK_ENQUEUE         0x00C0              /* Enqueue packet into TX FIFO. */
#define SMC_MSK_RELEASE         0x00A0              /* Release specific packet. */
#define SMC_MSK_REMOVE          0x0080              /* Remove then Release packet from top of RX FIFO. */
#define SMC_MSK_ALLOCATE        0x0020              /* Allocate memory for transmission. */

/* Packet number register. */
#define SMC_REG_PNR             (SMC_BASE + 0x02)

/* Allocation result register. */
#define SMC_REG_ARR             (SMC_BASE + 0x03)

/* FIFO ports register. */
#define SMC_REG_FIFO            (SMC_BASE + 0x04)
#define SMC_MSK_REMPTY          0x8000              /* No packets in RX FIFO. */
#define SMC_MSK_TEMPTY          0x0080              /* No packets in TX completion FIFO. */

/* Pointer register. */
#define SMC_REG_PTR             (SMC_BASE + 0x06)
#define SMC_MSK_RX              0x8000              /* Access packet from receive area. */
#define SMC_MSK_AUTOINCR        0x4000              /* Increment pointer register automatically. */
#define SMC_MSK_READ            0x2000              /* Reading operation through pointer. */

/* Data registers. */
#define SMC_REG_DATA1           (SMC_BASE + 0x08)
#define SMC_REG_DATA2           (SMC_BASE + 0x0A)

/* Interrupt status register. */
/* Interrupt acknowledge register. */
/* Interrupt mask register. */
#define SMC_REG_IST             (SMC_BASE + 0x0C)
#define SMC_REG_ACK             (SMC_BASE + 0x0C)
#define SMC_REG_MSK             (SMC_BASE + 0x0D)
#define SMC_MSK_ALLOCINT        0x08                /* Allocation successful (or mask). */
#define SMC_MSK_TXINT           0x02                /* Transmitted packet (or mask). */
#define SMC_MSK_RXINT           0x01                /* Received packet (or mask). */


/* Chip Registers and Masks: Bank 3. */

/* Revision Register. */
#define SMC_REG_REV             (SMC_BASE + 0x0A)


/*-----------------------------------------------------------------------------
Published-scope type definitions.
*/

/* Driver initialisation. */
typedef struct SMC_Initialise_tag {
    unsigned char   abySourceAddress[6]; /* Source address (MAC). */

  /**
   * - MAC Address
   * - Send and Receive callbacks.
   * Invoked when a packet has been successfully transmitted or received.
   * The callbacks occur in the context of the driver's interrupt handler, 
   * meaning the function should return as soon as possible.
   */
    void (*pfSendCallback)(void);
    void (*pfReceiveCallback)(const unsigned char* const packet, unsigned short length);
} SMC_InitialiseT;


#endif /* _SMC_LAN91C93_H_ */
