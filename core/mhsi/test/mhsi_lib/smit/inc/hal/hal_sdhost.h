#ifndef __HAL_SDHOST_H__
#define __HAL_SDHOST_H__

#include <cyg/kernel/kapi.h>

#include "hal_errors.h"
#include "hal_common.h"
#include "hal_core.h"
#include "hal_log.h"

#define HAL_SDHOST_SUPPORT_HOT_INSERT               (0)/*0 not support, 1 support*/
#define SUPPORT_CPU_WR                              (0)

/*Error code for return*/
#define HAL_SDHOST_OK                               0
#define HAL_SDHOST_CMD_FAILED                      -1
#define HAL_SDHOST_DAT_FAILED                      -2
#define HAL_SDHOST_DAT_TIMEOUT                     -3
#define HAL_SDHOST_CARD_NOT_SUPPORT                -4
#define HAL_SDHOST_CARD_REMOVED                    -5
#define HAL_SDHOST_CARD_PROTECTED                  -6

/*Type of card*/
#define HAL_SDHOST_REMOVED			                -2
#define HAL_SDHOST_NOT_SUPPORT             			-1
#define HAL_SDHOST_UNKNOW				            0
#define HAL_SDHOST_SD			         	        1
#define HAL_SDHOST_MMC				                2
#define HAL_SDHOST_SDIO				            	3

/*Type of request*/
#define HAL_SDHOST_REQUEST_READ 					0
#define HAL_SDHOST_REQUEST_WRITE 					1


/*Message ID for callback*/
#define HAL_SDHOST_MSG_CARD_INSERT          		1
#define HAL_SDHOST_MSG_CARD_REMOVE          		2


/*DMA flag*/
#define HAL_SDHOST_DMA_DISABLE                      0
#define HAL_SDHOST_DMA_ENABLE                       1


/*Timeout for infinite*/
#define HAL_SDHOST_TIMOUT_INFINITE                  0xFFFFFFFF

struct sdhost_cid
{
    uint32_t one                            		:1 ;
    uint32_t crc7                           		:7 ;
    uint32_t manufacture_data               		:12;
    uint32_t reserved                       		:4 ;
    uint32_t product_sn                     		:32;
    uint32_t product_revision               		:8 ;
    uint32_t product_name1                  		   ;
    uint32_t product_name2                  		:8 ;
    uint32_t oem_id                         		:16;
    uint32_t manufacture_id                 		:8 ;
} ;

struct sdhost_csd
{
    union
    {
        struct
        {		  //> csd 2.0
        	uint32_t one							:1;
        	uint32_t crc							:7;
        	uint32_t reserved5						:2;
        	uint32_t file_format					:2;
        	uint32_t tmp_write_protect				:1;
        	uint32_t perm_write_protect				:1;
        	uint32_t copy							:1;
        	uint32_t file_format_grp				:1;
        	uint32_t reserved4						:5;
        	uint32_t write_bl_partial				:1;
        	uint32_t write_bl_len					:4;
        	uint32_t r2w_factor						:3;
        	uint32_t reserved3						:2;
        	uint32_t wp_grp_enable					:1;

        	uint32_t wp_grp_size					:7;
        	uint32_t sector_size					:7;
        	uint32_t erase_blk_en					:1;
        	uint32_t reserved2						:1;
        	uint32_t c_size_l						:16;

        	uint32_t c_size_h						:6;
        	uint32_t reserved1						:6;
        	uint32_t dsr_imp						:1;
        	uint32_t read_blk_misalign				:1;
        	uint32_t write_blk_misalign				:1;
        	uint32_t read_bl_partial				:1;
        	uint32_t read_bl_len					:4;
        	uint32_t ccc							:12;

        	uint32_t tran_speed						:8;
        	uint32_t nsac							:8;
        	uint32_t taac							:8;
        	uint32_t reserved0						:6;
        	uint32_t csd_structure					:2;
        }v20;

        struct v10
        {				//> csd 1.0
        	uint32_t one							:1;
        	uint32_t crc							:7;
        	uint32_t reserved5						:2;
        	uint32_t file_format					:2;
        	uint32_t tmp_write_protect				:1;
        	uint32_t perm_write_protect				:1;
        	uint32_t copy							:1;
        	uint32_t file_format_grp				:1;
        	uint32_t reserved4						:5;
        	uint32_t write_bl_partial				:1;
        	uint32_t write_bl_len					:4;
        	uint32_t r2w_factor						:3;
        	uint32_t reserved3						:2;
        	uint32_t wp_grp_enable					:1;
        	uint32_t wp_grp_size					:7;
        	uint32_t sector_size					:7;
        	uint32_t erase_blk_en					:1;
            uint32_t c_size_mult                	:3;
            uint32_t vdd_w_curr_max             	:3;
            uint32_t vdd_w_curr_min             	:3;
            uint32_t vdd_r_curr_max             	:3;
            uint32_t vdd_r_curr_min             	:3;
            uint32_t c_size_l                   	:2;
            uint32_t c_size_h                   	:10;
            uint32_t reserved1                  	:2;
        	uint32_t dsr_imp						:1;
        	uint32_t read_blk_misalign				:1;
        	uint32_t write_blk_misalign				:1;
        	uint32_t read_bl_partial				:1;
        	uint32_t read_bl_len					:4;
        	uint32_t ccc							:12;
        	uint32_t tran_speed						:8;
        	uint32_t nsac							:8;
        	uint32_t taac							:8;
        	uint32_t reserved0						:6;
        	uint32_t csd_structure					:2;
        } v10;
    }u ;
} ;

struct sdhost_scr
{
    uint32_t 				scr_structre;
    uint32_t 				sd_spec;
    uint32_t 				data_status_after_erase;
    uint32_t 				sd_security;
    uint32_t 				sd_bus_widths;

} ;

struct sdhost_card
{

    int32_t            	    type;

    uint32_t            	rca;
    uint32_t            	ocr;
    struct sdhost_cid   	cid;
    struct sdhost_csd   	csd;
    struct sdhost_scr   	scr;

} ;

struct sdhost_request
{

    uint32_t 				type;
    uint32_t 				block_addr;
    uint32_t 				block_num;
    uint8_t* 				buffer;
} ;



struct sdhost
{

    uint32_t                dma_flag;
    struct sdhost_card      card;

    cyg_flag_t              cmd_event;
    cyg_flag_t              dat_event;

    hal_callback_func_t     callback;

    cyg_handle_t            intr_handle;
    uint32_t                intr_status;
    cyg_interrupt           intr_obj;
    void*                   priv;
} ;

/*return value: SDH_OK*/
int hal_sdhost_init(struct sdhost* host);

/*return value: SDH_NOT_SUPPORT,SDH_SD,SDH_SDIO,SDH_MMC,SDH_UNKNOW*/
int hal_sdhost_get_card_type(struct sdhost* host);

int hal_sdhost_request(struct sdhost* host, struct sdhost_request* request);

int hal_sdhost_is_removed(struct sdhost* host);

int hal_sdhost_is_write_protected(struct sdhost* host);



#endif

