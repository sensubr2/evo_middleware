/**
 * @file        uei_cec_interface.h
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

#ifndef __uei_cec_interface_h_
#define __uei_cec_interface_h_

#include "uei_types.h"
#include "uei_cec_interface_types.h"

#ifdef __cplusplus
extern "C" {
#endif

LIBQSP_API
UEI_result_t    UEI_register_cec_callback_functions(UEI_cec_module_init_t cb_init,
                                                    UEI_cec_module_release_t cb_release,
                                				    UEI_cec_module_ping_t cb_ping,
                                				    UEI_cec_module_write_t cb_write,
                                				    UEI_cec_module_write_direct_t cb_write_direct,
                                				    UEI_cec_module_read_t cb_read,
                                				    UEI_cec_module_get_address_t cb_get_address );

LIBQSP_API
UEI_result_t   UEI_register_cec_callbacks ( UEI_cec_module_register_t * reg );

#ifdef __cplusplus
}
#endif

#endif /* __CEC_HAL_H__ */
