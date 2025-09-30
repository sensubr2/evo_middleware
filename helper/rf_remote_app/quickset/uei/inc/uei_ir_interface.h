/**
 * @file        uei_ir_interface.h
 * @brief       definitions for IR discovery/control module
 *
 */

/*
 * Copyright 2015 Universal Electronics Inc. All Rights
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
#ifndef __uei_ir_interface_h_
#define __uei_ir_interface_h_

#include "uei_types.h"
#include "uei_ir_interface_types.h"

#ifdef __cplusplus
extern "C" {
#endif

LIBQSP_API
UEI_result_t    UEI_register_ir_callbacks ( UEI_ir_module_register_t * reg );

LIBQSP_API
UEI_result_t    UEI_register_ir_callback_functions(UEI_ir_module_init_t                    cb_init                      ,
                                                   UEI_ir_module_setup_activities_t        cb_setup_activities          ,
                                                   UEI_ir_module_blast_key_t               cb_blast_key                 ,
                                                   UEI_ir_module_blast_pattern_t           cb_blast_pattern             ,
                                                   UEI_ir_module_download_codeset_t        cb_download_codeset          ,
                                                   UEI_ir_module_download_codeset_binary_t cb_download_codeset_binary   ,
                                                   UEI_ir_module_codeset_get_keys_t        cb_codeset_get_keys          ,
                                                   UEI_ir_module_stop_ir_t                 cb_stop_ir                   ,
                                                   UEI_ir_module_delete_codeset_t          cb_delete_codeset            ,
                                                   UEI_ir_module_custom_command_t          cb_custom_command            ,
                                                   UEI_ir_module_learn_key_t               cb_learn_key                 ,
                                                   UEI_ir_module_learn_key_delete_t        cb_learn_key_delete          ,
                                                   UEI_ir_module_release_t                 cb_release                   ,
                                                   UEI_zipir_module_setup_activities_t     cb_zipir_module_setup_activities);

#ifdef __cplusplus
}
#endif

#endif /* __IR_MODULE_H__ */
