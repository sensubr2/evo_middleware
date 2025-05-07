#ifndef CYGONCE_HAL_VAR_IO_H
#define CYGONCE_HAL_VAR_IO_H
//=============================================================================
//
//      var_io.h
//
//      Variant specific registers
//
//=============================================================================
// ####ECOSGPLCOPYRIGHTBEGIN####
// -------------------------------------------
// This file is part of eCos, the Embedded Configurable Operating System.
// Copyright (C) 2008, 2009 Free Software Foundation, Inc.
//
// eCos is free software; you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free
// Software Foundation; either version 2 or (at your option) any later
// version.
//
// eCos is distributed in the hope that it will be useful, but WITHOUT
// ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
// FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
// for more details.
//
// You should have received a copy of the GNU General Public License
// along with eCos; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
//
// As a special exception, if other files instantiate templates or use
// macros or inline functions from this file, or you compile this file
// and link it with other works to produce a work based on this file,
// this file does not by itself cause the resulting work to be covered by
// the GNU General Public License. However the source code for this file
// must still be made available in accordance with section (3) of the GNU
// General Public License v2.
//
// This exception does not invalidate any other reasons why a work based
// on this file might be covered by the GNU General Public License.
// -------------------------------------------
// ####ECOSGPLCOPYRIGHTEND####
//=============================================================================
//#####DESCRIPTIONBEGIN####
//
// Author(s):   nickg
// Date:        2008-07-30
// Purpose:     SMiT variant specific registers
// Description:
// Usage:       #include <cyg/hal/var_io.h>
//
//####DESCRIPTIONEND####
//
//=============================================================================

#include <pkgconf/hal_cortexm_sm1670.h>

#include <cyg/hal/plf_io.h>

//=============================================================================
// Peripherals

//SM1670 BASE ADDR DEFINES
#define CYGHWR_HAL_SM1670_SCTRL         0x40000000   //1K
#define CYGHWR_HAL_SM1670_MPU           0x40000400   //1K
#define CYGHWR_HAL_SM1670_GDMA          0x40000800   //1K
#define CYGHWR_HAL_SM1670_SHA           0x40000C00   //1K
#define CYGHWR_HAL_SM1670_KEYLADDER     0x40001000   //1K
#define CYGHWR_HAL_SM1670_AESEDS        0x40001400   //1K
#define CYGHWR_HAL_SM1670_RTIC          0x40001800   //1K
#define CYGHWR_HAL_SM1670_SDIO_HOST     0x40001C00   //512, SDIO_HOST
//0x40001E00-0x40001FFF         reserved
#define CYGHWR_HAL_SM1670_SDIO_DEV      0x40002000   //256
#define CYGHWR_HAL_SM1670_SDMA          0x40002100   //256, SDMA
//0x40002200-0x400025FF         reserved
#define CYGHWR_HAL_SM1670_EBI           0x40002600   //256
#define CYGHWR_HAL_SM1670_SDMC          0x40002700   //256
#define CYGHWR_HAL_SM1670_OTP           0x40002800   //256
#define CYGHWR_HAL_SM1670_RNG           0x40002900   //256
//from 0x40002A00 to 0x40003FFF reserved
#define CYGHWR_HAL_SM1670_RSA           0x40004000   //4k
#define CYGHWR_HAL_SM1670_TSB           0x40005000   //4k
#define CYGHWR_HAL_SM1670_NFC           0x40006000   //4k
//0x40007000-0x40007FFF         reserved
#define CYGHWR_HAL_SM1670_CMI           0x40008000   //8k
//0x4000A000-0x4000BFFF         reserved
#define CYGHWR_HAL_SM1670_SC0           0x4000C000   //256
#define CYGHWR_HAL_SM1670_SC1           0x4000C100   //256
#define CYGHWR_HAL_SM1670_UART0         0x4000C000
#define CYGHWR_HAL_SM1670_UART1         0x4000C100
#define CYGHWR_HAL_SM1670_SSP           0x4000C200   //256
#define CYGHWR_HAL_SM1670_IIC           0x4000C300   //256
#define CYGHWR_HAL_SM1670_TIMER         0x4000C400   //256
#define CYGHWR_HAL_SM1670_GPIO          0x4000C500   //256
//0x4000C600-0x4000FFFF         reserved
#define CYGHWR_HAL_SM1670_TSP           0x40010000   //64k
#define CYGHWR_HAL_SM1670_USB           0x40020000   //64k

#define CYGHWR_HAL_SM1670_IRAM          0x20000000   //96k
#define CYGHWR_HAL_SM1670_IRAM_BIT      0x20000000   //96K


//=============================================================================
// Device signature and ID registers

#define CYGHWR_HAL_SM1670_DEV_SIG                0x1FFFF7E0
#define CYGHWR_HAL_SM1670_DEV_SIG_RSIZE(__s)     (((__s)>>16)&0xFFFF)
#define CYGHWR_HAL_SM1670_DEV_SIG_FSIZE(__s)     ((__s)&0xFFFF)

#define CYGHWR_HAL_SM1670_MCU_ID                 0xe0042000
#define CYGHWR_HAL_SM1670_MCU_ID_DEV(__x)        ((__x)&0xFFF)
#define CYGHWR_HAL_SM1670_MCU_ID_DEV_MEDIUM      0x410
#define CYGHWR_HAL_SM1670_MCU_ID_DEV_HIGH        0x414
#define CYGHWR_HAL_SM1670_MCU_ID_REV(__x)        (((__x)>>16)&0xFFFF)

//=============================================================================
// RCC
//
// Not all registers are described here

//=============================================================================
// Realtime Clock

// CRH fields


// CRL fields


//=============================================================================
// External interrupt controller

//=============================================================================
// GPIO ports

// DMA controller register definitions.

//=============================================================================
// UARTs
#define CYGHWR_HAL_SM1670_UART_TB                       0x00
#define CYGHWR_HAL_SM1670_UART_RB                       0x04
#define CYGHWR_HAL_SM1670_UART_SCT                      0x08
#define CYGHWR_HAL_SM1670_UART_FCS                      0x0C
#define CYGHWR_HAL_SM1670_UART_DST                      0x10
#define CYGHWR_HAL_SM1670_UART_DCT                      0x14
#define CYGHWR_HAL_SM1670_UART_BRG                      0x1C

// DCT bits
#define CYGHWR_HAL_SM1670_UART_DCT_SPM                  BIT_( 4)
#define CYGHWR_HAL_SM1670_UART_DCT_DPX                  BIT_(11)
#define CYGHWR_HAL_SM1670_UART_DCT_TXEN                 BIT_(12)
#define CYGHWR_HAL_SM1670_UART_DCT_RXEN                 BIT_(13)
#define CYGHWR_HAL_SM1670_UART_DCT_TXRST                BIT_(14)
#define CYGHWR_HAL_SM1670_UART_DCT_RXRST                BIT_(15)
#define CYGHWR_HAL_SM1670_UART_DCT_PARITY_NONE          VALUE_(5,0)
#define CYGHWR_HAL_SM1670_UART_DCT_PARITY_RESERVE       VALUE_(5,1)
#define CYGHWR_HAL_SM1670_UART_DCT_PARITY_EVEN          VALUE_(5,4)
#define CYGHWR_HAL_SM1670_UART_DCT_PARITY_ODD           VALUE_(5,5)
#define CYGHWR_HAL_SM1670_UART_DCT_PARITY_0             VALUE_(5,6)
#define CYGHWR_HAL_SM1670_UART_DCT_PARITY_1             VALUE_(5,7)

// DST bits
#define CYGHWR_HAL_SM1670_UART_DST_INT_TX               BIT_(27)
#define CYGHWR_HAL_SM1670_UART_DST_INT_RX               BIT_(26)
#define CYGHWR_HAL_SM1670_UART_DST_INT_ERR              BIT_(25)
#define CYGHWR_HAL_SM1670_UART_DST_INT_DT               BIT_(24)
#define CYGHWR_HAL_SM1670_UART_DST_FE                   BIT_(23)
#define CYGHWR_HAL_SM1670_UART_DST_OPE                  BIT_(22)
#define CYGHWR_HAL_SM1670_UART_DST_BPRE                 BIT_(21)
#define CYGHWR_HAL_SM1670_UART_DST_BPTE                 BIT_(20)
#define CYGHWR_HAL_SM1670_UART_DST_RXOV                 BIT_(17)
#define CYGHWR_HAL_SM1670_UART_DST_TXOV                 BIT_(16)
#define CYGHWR_HAL_SM1670_UART_DST_RXFF                 BIT_(11)
#define CYGHWR_HAL_SM1670_UART_DST_RXEF                 BIT_(10)
#define CYGHWR_HAL_SM1670_UART_DST_RXTO                 BIT_( 9)
#define CYGHWR_HAL_SM1670_UART_DST_RXAF                 BIT_( 8)
#define CYGHWR_HAL_SM1670_UART_DST_THEF                 BIT_( 3)
#define CYGHWR_HAL_SM1670_UART_DST_TXFF                 BIT_( 2)
#define CYGHWR_HAL_SM1670_UART_DST_TXEF                 BIT_( 1)
#define CYGHWR_HAL_SM1670_UART_DST_TXAE                 BIT_( 0)



//SCT bits
#define CYGHWR_HAL_SM1670_UART_INT_TX_EN                BIT_( 7)
#define CYGHWR_HAL_SM1670_UART_INT_RX_EN                BIT_( 6)
#define CYGHWR_HAL_SM1670_UART_INT_ERR_EN               BIT_( 5)
#define CYGHWR_HAL_SM1670_UART_SCT_EN                   BIT_( 0)

//FCS bits
#define CYGHWR_HAL_SM1670_UART_FCS_TXC_MASK             MASK_(8, 6)
#define CYGHWR_HAL_SM1670_UART_FCS_RXC_MASK             MASK_(24, 6)

//FIFO bytes
#define CYGHWR_HAL_SM1670_UART_TX_FIFO_MAX              (32)
#define CYGHWR_HAL_SM1670_UART_RX_FIFO_MAX              (32)

// UART GPIO pins

#ifndef __ASSEMBLER__

__externC void hal_sm1670_uart_setbaud( CYG_ADDRESS uart, cyg_uint32 baud );

#endif

//=============================================================================
// SPI interface register definitions.

//=============================================================================
// USB interface register definitions.

//=============================================================================
// Timers
//
// This currently only defines the basic registers and functionality
// common to all timers.

//=============================================================================
// Flash controller

//
//=============================================================================
// Power control

// CR fields

// CSR fields

// Functions and macros to reset the backup domain as well as
// enable/disable backup domain write protection.
/*
__externC void hal_sm1670_bd_protect( int protect );

#define CYGHWR_HAL_SM1670_BD_RESET()                                         \
    CYG_MACRO_START                                                         \
    HAL_WRITE_UINT32(CYGHWR_HAL_SM1670_RCC+CYGHWR_HAL_SM1670_RCC_BDCR,        \
                     CYGHWR_HAL_SM1670_RCC_BDCR_BDRST);                      \
    HAL_WRITE_UINT32(CYGHWR_HAL_SM1670_RCC+CYGHWR_HAL_SM1670_RCC_BDCR, 0);    \
    CYG_MACRO_END

#define CYGHWR_HAL_SM1670_BD_PROTECT(__protect )                         \
    hal_sm1670_bd_protect( __protect )
*/
//=============================================================================
// FSMC
//
// These registers are usually set up in hal_system_init() using direct
// binary values. Hence we don't define all the fields here (of which
// there are many).


//-----------------------------------------------------------------------------
// end of var_io.h
#endif // CYGONCE_HAL_VAR_IO_H
