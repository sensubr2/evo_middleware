/**
 * @file        uei_cec_interface_types.h
 * @brief       definitions for CEC hardware abstraction layer
 *
 */

/*
 * Copyright 2013-2015 Universal Electronics Inc. All Rights
 * Reserved.
 *
 * NOTICE:  You are permitted to use this file only in
 * accordance with the terms of the Universal Electronic Inc.
 * license agreement under which it was obtained.
 * Redistribution, publication, or distribution in any form is
 * not permitted without a separate license.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER(S) "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND
 * FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE COPYRIGHT OWNER(S) BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 */

#ifndef __uei_cec_interface_types_h_
#define __uei_cec_interface_types_h_

#include "uei_types.h"

typedef UEI_result_t (*UEI_cec_module_init_t)         ( void );
typedef UEI_result_t (*UEI_cec_module_release_t)      ( void );
typedef UEI_result_t (*UEI_cec_module_ping_t)         ( UEI_u8 dest_addr );
typedef UEI_result_t (*UEI_cec_module_write_t)        ( UEI_u8 *message, UEI_size_t length );
typedef UEI_result_t (*UEI_cec_module_write_direct_t) ( const UEI_u8 *message, UEI_size_t length );
typedef UEI_size_t   (*UEI_cec_module_read_t)         ( UEI_u8 *buffer, UEI_size_t buffer_size );
/**
 * @brief       Definition of the SDK get cec host logic address
 *              callback. As of SDK 3.1 only one host logic
 *              address (addresses[0]) is used.
 *
 * @param addresses     buffer for driver module to put host 
 *                      logic address(es).
 *
 * @param address_sz    byte size of the "addresses" parameter
 * 
 * @ingroup     CEC callback
 * @return      Returns ueic_success or check 
 *              ueic_status_errorToString for actual error code.
 */
typedef UEI_result_t (*UEI_cec_module_get_address_t)  ( UEI_u8 * addresses, UEI_size_t address_sz  );

typedef struct {
    UEI_cec_module_init_t            cb_init            ;
    UEI_cec_module_release_t         cb_release         ;
    UEI_cec_module_ping_t            cb_ping            ;
    UEI_cec_module_write_t           cb_write           ;
    UEI_cec_module_write_direct_t    cb_write_direct    ;
    UEI_cec_module_read_t            cb_read            ;
    UEI_cec_module_get_address_t     cb_get_address     ;

} UEI_cec_module_register_t;

#endif /* __uei_cec_interface_types_h_ */
