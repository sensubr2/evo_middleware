/**
 * @file        uei_ir_interface_types.h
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
#ifndef __uei_ir_interface_types_h_
#define __uei_ir_interface_types_h_

#include "uei_types.h"

typedef struct UEI_key_map_macro_entry_s{                
    char                codeset[6]      ;                                             
    UEI_func_id_t       blast_key       ;                                             
    UEI_u16             blast_timing_ms ;                                             
    UEI_u16             macro_delay_ms  ;                                             
    UEI_u16             power_on_ms     ;                                             
}UEI_key_map_macro_entry_t;                                                           
                                            
#define macro_lenght        macro_length

typedef struct UEI_key_map_macro_s{                                              
    UEI_func_id_t               macro_function    ;                              
    UEI_size_t                  macro_length      ;                              
    UEI_key_map_macro_entry_t * macro_list        ;                              
                                                                                 
}UEI_key_map_macro_t;                                                            
                                                                         
                                                                                                                                
typedef struct{                                                                                                                 
    UEI_func_id_t   uei_key   ;                                                                                                        
    char            codeset[6];                                                                                                        
}UEI_key_map_entry_t;                                                                                                           
                                                                                                                                
typedef struct{                                                                                                                 
    UEI_size_t              total_keys;                                                  
    UEI_key_map_entry_t **  keys;                                                        
                                                                                                                                       
    UEI_size_t            total_macros;                                                                                               
    UEI_key_map_macro_t ** macros;                                                                                                     
}UEI_key_map_t;  

/* start for splitting zipir */

/* table 1, i_codeset and key binary map table */
typedef struct ucp_ics_bin_s
{
    UEI_u32 kbin_size;
    UEI_u8* key_bin;
    char i_codeset[6];    
} UEI_ics_bin_t;

typedef struct
{
    int count;
    UEI_ics_bin_t** ics_bins;
} UEI_ics_binaries_t;

/* key info passed to remote */
typedef struct {
    /*UEI_u16 dev_idx; */ 
    UEI_u16 phy_id;
    UEI_u16 ctrl_id;
    UEI_u16 is_macro;
    char i_codeset[6];
} UEI_zipir_key_data_t;                                                                                                   
   
/* table 2, 3 */                                                                                                                            
typedef struct{                                                                                                                 
    UEI_size_t total_keys;                                                  
    UEI_zipir_key_data_t**  rm_keys;                                                        
                                                                                                                                       
    UEI_size_t total_macros;                                                                                               
    UEI_key_map_macro_t** macros;                                                                                                     
}UEI_zipir_key_map_t;   
     
/* finish for splitting zipir */  
                                                                                                                    
                                                                              
typedef struct{                                                                
    UEI_s32     total_codesets;                                                
    char   **   codesets;                                                      
}UEI_codesets_list_t;                                                          


typedef UEI_result_t (*UEI_ir_module_init_t)             ( UEI_name_t              config );


typedef UEI_result_t (*UEI_ir_module_release_t)          ( void );

typedef UEI_result_t (*UEI_ir_module_setup_activities_t) ( UEI_u32                     activity_id,
                                                           const UEI_key_map_t       * key_map,
                                                           const UEI_codesets_list_t * ex_codesets );

/**
 * @brief        Zipir sets up blaster with zipir keymap and codeset binaries
 *
 * @param        activity_id - activity index
 *
 * @param        p_zkeyMap - zipir keymap and macro info tables
 *
 * @param        p_ics_bins - zipir codeset binary table
 *
 * @return       ueic_success or failure
 *
 * @ingroup      ZipIR Setup
 *
 */
							   
typedef UEI_result_t (*UEI_zipir_module_setup_activities_t) ( UEI_u32                   activity_id,
                                                              const UEI_zipir_key_map_t * p_zkeyMap,
                                                              const UEI_ics_binaries_t  * p_ics_bins);							   

typedef UEI_result_t (*UEI_ir_module_blast_key_t)        ( UEI_name_t         blaster_name,
                                                           UEI_name_t         codeset, 
                                                           UEI_func_id_t      bkey, 
                                                           UEI_blast_mode_t   mode,
                                                           UEI_device_idx_t   dev_idx );

typedef UEI_result_t (*UEI_ir_module_blast_pattern_t)    ( UEI_name_t         blaster_name,
                                                           UEI_u16            learned_data_id, 
                                                           UEI_u8           * ir_pattern, 
                                                           UEI_u16            ir_pattern_sz, 
                                                           UEI_blast_mode_t   mode,
                                                           UEI_device_idx_t   dev_idx );


typedef UEI_result_t (*UEI_ir_module_download_codeset_t) ( UEI_name_t codeset_name );
typedef UEI_result_t (*UEI_ir_module_download_codeset_binary_t) ( UEI_name_t codeset_name,
                                                                  const UEI_u8 * image,
                                                                  UEI_u32 image_len );
typedef UEI_result_t (*UEI_ir_module_codeset_get_keys_t) ( UEI_name_t codeset_name, UEI_u8 * buf_256 );
typedef UEI_result_t (*UEI_ir_module_stop_ir_t)          ( void );
typedef UEI_result_t (*UEI_ir_module_delete_codeset_t)   ( UEI_name_t codeset_name );
typedef UEI_result_t (*UEI_ir_module_custom_command_t)   ( const UEI_u8 * command,
                                                           UEI_u32 command_len,
                                                           UEI_u8 * response,
                                                           UEI_u32 * response_len );


typedef UEI_result_t  (*UEI_ir_module_learn_key_t )    (  UEI_name_t  blaster_name, /* optional blaster name */
                                                          UEI_u16     learned_data_id, 
                                                          UEI_u8    **learned_ir_data,  /* out put bininary */ 
                                                          UEI_u16    *ir_pattern_sz  ); /* out put bininary size */ 

typedef UEI_result_t  (*UEI_ir_module_learn_key_delete_t) ( UEI_name_t  blaster_name, /* optional blaster name */
                                                            UEI_u16     learned_data_id ); 





typedef struct {
    UEI_ir_module_init_t                    cb_init                     ;
    UEI_ir_module_setup_activities_t        cb_setup_activities         ;
    UEI_ir_module_blast_key_t               cb_blast_key                ;
    UEI_ir_module_blast_pattern_t           cb_blast_pattern            ;
    UEI_ir_module_download_codeset_t        cb_download_codeset         ;
    UEI_ir_module_download_codeset_binary_t cb_download_codeset_binary  ;
    UEI_ir_module_codeset_get_keys_t        cb_codeset_get_keys         ;
    UEI_ir_module_stop_ir_t                 cb_stop_ir                  ;
    UEI_ir_module_delete_codeset_t          cb_delete_codeset           ;
    UEI_ir_module_custom_command_t          cb_custom_command           ;
    UEI_ir_module_learn_key_t               cb_learn_key                ;
    UEI_ir_module_learn_key_delete_t        cb_learn_key_delete         ;
    UEI_ir_module_release_t                 cb_release                  ;
    UEI_zipir_module_setup_activities_t     cb_zipir_setup_activities   ;
}UEI_ir_module_register_t;

#endif /* __uei_ir_interface_types_h_ */
