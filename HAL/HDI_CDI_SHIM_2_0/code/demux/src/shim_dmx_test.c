/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_dmx_test.c
*  Author              :  Babu Shanmugam
*  Originated          :  01/09/2008
*
*  Description         :  Demux code
*
*******************************************************************************/
#define CDI_IOCTL_DEFINITIONS "ioctl_magic.h"

#include <fcntl.h>
#include <semaphore.h>
#include <pthread.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>

#include "xtvtypes_new_xi64.h"
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdisectn.h"
#include "ucos.h"
#include "hdicore.h" /* driver sync sem */
#include "common.h"
#include "demuxcommon.h"
#include "demuxcontrol.h"
#include "demuxelementaryfilter.h"
#include "demuxsectionfilter.h"
#include "demuxclockfilter.h"
#include "demuxtpidfilter.h"
#include "demuxtschannel.h"
#include "demuxremux.h"
#include "clocksync.h"
#include "tuner.h"

#include "shim_dmx_common.h"
#include "shim_dmx_priv.h"
#include "shim_dmx_test.h"

extern void DebugMonitorTask(void *pdata);
extern unsigned int debug_loglevel;
void do_channel_change(int tschannel_no, int index);
void start_pes_filtering();
void stop_pes_filtering();
void test_pes_filtering();
void test_section_filtering();

#define DMX_TEST_TELETEXT_PID    (810)
#define DMX_TEST_SUBTITLE_PID    (810)

int main(){
    
    OSAddTask(DebugMonitorTask, 0, 0, 0);
    sleep(2);
    debug_loglevel = (1<<3);
    setup_cdi_devices();
    debug_loglevel = 0xF;
    
    HDIDemuxInit();

    printf("\n\n ********* DEMUX test started ********\n");
    do_channel_change(0, 0);
    //test_pes_filtering();
    test_section_filtering();
    printf("\n\n ******** Section filtering request done ******\n");
    while(1)sleep(1);
    printf("\n\n ******** Main returning 0 ******\n");
    return 0;
}


void do_channel_change(int tschannel_no, int index){
    ESDESC pid_list[3];
    static int check = 0;
    CHANNEL_CHANGE_PARAMS temp = channel_params[index];

    if(check){
        HDIDisablePcrRecoveryXt(0);
        HDIDemuxUnrouteXt(0);
        printf("\n ---- !!! Demux unrouted !!! ----\n");        
    }
    stop_decoders();

    request_tuner_tune(temp.mode, temp.frequency, temp.fec, temp.inversion, temp.symbolrate);
    
    HDIDemuxRouteXt(tschannel_no, 1, PDT_SATFRONTEND, 0, CDT_DECODER, 0);
    printf("\n ---- !!! Demux routed !!! ----\n");

    printf("\n ---- !!! Setting the PIDs !!! ----\n");
    pid_list[0].es_pid = temp.video_pid;
    pid_list[0].type   = ESD_VIDEO;
    pid_list[1].es_pid = temp.audio_pid;
    pid_list[1].type   = ESD_AUDIO;
    pid_list[2].es_pid = temp.pcr_pid;
    pid_list[2].type   = ESD_PCR;
    
    HDISetConsumerPidsXt(tschannel_no, 3, &pid_list);

    HDIEnablePcrRecoveryXt(tschannel_no);
    
    start_decoders();
    //check = 1;
}


void test_pes_filtering(){
    while(1){
        ESDESC pid_list = {DMX_TEST_TELETEXT_PID, ESD_TELETEXT};
        HDISetConsumerPidsXt(0, 1, &pid_list);
        
        start_pes_filtering();
        //sleep(10);
        sleep(10);
        stop_pes_filtering();
        sleep(2);
    }
}

/* Continuous filtering on a single pid and different params*/
void test_section_filtering_1(){
    SUB_TABLE_PARAMS sub_table_filter_params_p;
    ACQUISITION_PARAMS acquisition_filter_params_p;
    TAG acquisition_tag_p;
        
    while(1){
        sub_table_filter_params_p.sub_table_id_mask = EXTENSIONS_NONE;
        sub_table_filter_params_p.table_id          = 0x0;
        acquisition_filter_params_p.acquisition_mask    = ACQUIRE_SUB_TABLE;
        acquisition_filter_params_p.pid                 = 0x0;

        HDIRequestSectionAcquisitionXt(0, 
                                        &sub_table_filter_params_p, 
                                        &acquisition_filter_params_p, 
                                        1, 
                                        0, 
                                        &acquisition_tag_p);
        sleep(5);
        acquisition_filter_params_p.acquisition_mask    = ACQUIRE_SECTIONS_VERSION;
        HDIRequestSectionAcquisitionXt(0, 
                                &sub_table_filter_params_p, 
                                &acquisition_filter_params_p, 
                                1, 
                                0, 
                                &acquisition_tag_p);
        sleep(3);
        HDICancelSectionAcquisitionXt(0, acquisition_tag_p);
        sleep(3);
    }
}


/* Continous section filterin on different pids */
void test_section_filtering_2(){
    SUB_TABLE_PARAMS sub_table_filter_params_p;
    ACQUISITION_PARAMS acquisition_filter_params_p;
    TAG acquisition_tag_p_1, acquisition_tag_p_2;
        
    while(1){
        sub_table_filter_params_p.sub_table_id_mask = EXTENSIONS_NONE;
        sub_table_filter_params_p.table_id          = 0x0;
        acquisition_filter_params_p.acquisition_mask    = ACQUIRE_SUB_TABLE;
        acquisition_filter_params_p.pid                 = 0x0;

        HDIRequestSectionAcquisitionXt(0, 
                                        &sub_table_filter_params_p, 
                                        &acquisition_filter_params_p, 
                                        1, 
                                        0, 
                                        &acquisition_tag_p_1);
        sleep(5);
        acquisition_filter_params_p.pid    = 0x10;
        HDIRequestSectionAcquisitionXt(0, 
                                &sub_table_filter_params_p, 
                                &acquisition_filter_params_p, 
                                1, 
                                0, 
                                &acquisition_tag_p_2);
        sleep(3);
        HDICancelSectionAcquisitionXt(0, acquisition_tag_p_1);
        sleep(3);
        HDICancelSectionAcquisitionXt(0, acquisition_tag_p_2);
        sleep(3);
    }
}

/* Continous section filterin on different pids and different params for different PIDs */
void test_section_filtering_3(){
    SUB_TABLE_PARAMS sub_table_filter_params_p;
    ACQUISITION_PARAMS acquisition_filter_params_p;
    TAG tag_1, tag_2, tag_1_1, tag_2_1;
        
    while(1){
        sub_table_filter_params_p.sub_table_id_mask = EXTENSIONS_NONE;
        sub_table_filter_params_p.table_id          = 0x0;
        acquisition_filter_params_p.acquisition_mask    = ACQUIRE_SUB_TABLE;
        acquisition_filter_params_p.pid                 = 0x0;

        HDIRequestSectionAcquisitionXt(0, 
                                        &sub_table_filter_params_p, 
                                        &acquisition_filter_params_p, 
                                        1, 
                                        0, 
                                        &tag_1);
        sleep(5);
        acquisition_filter_params_p.acquisition_mask    = ACQUIRE_SECTIONS_VERSION;
        HDIRequestSectionAcquisitionXt(0, 
                                &sub_table_filter_params_p, 
                                &acquisition_filter_params_p, 
                                1, 
                                0, 
                                &tag_1_1);
        sleep(3);
        acquisition_filter_params_p.pid    = 0x10;
        acquisition_filter_params_p.acquisition_mask    = ACQUIRE_SUB_TABLE;        
        HDIRequestSectionAcquisitionXt(0, 
                                        &sub_table_filter_params_p, 
                                        &acquisition_filter_params_p, 
                                        1, 
                                        0, 
                                        &tag_2);
        sleep(3);
        acquisition_filter_params_p.acquisition_mask    = ACQUIRE_SECTIONS_VERSION;
        HDIRequestSectionAcquisitionXt(0, 
                                &sub_table_filter_params_p, 
                                &acquisition_filter_params_p, 
                                1, 
                                0, 
                                &tag_2_1);
        sleep(3);  
        HDICancelSectionAcquisitionXt(0, tag_1_1);
        sleep(3);
        HDICancelSectionAcquisitionXt(0, tag_2_1);
        sleep(3);
        HDICancelSectionAcquisitionXt(0, tag_2);
        sleep(3);
    }
}

extern live_section_req;
void test_section_filtering(){
    //test_section_filtering_3();
    SUB_TABLE_PARAMS sub_table_filter_params_p;
    ACQUISITION_PARAMS acquisition_filter_params_p;
    TAG acquisition_tag_p_1, acquisition_tag_p_2;

    sub_table_filter_params_p.sub_table_id_mask = EXTENSIONS_NONE;
    sub_table_filter_params_p.table_id          = 0x0;
    acquisition_filter_params_p.acquisition_mask    = ACQUIRE_SUB_TABLE;
    acquisition_filter_params_p.pid                 = 0x0;

    HDIRequestSectionAcquisitionXt(0, 
                                    &sub_table_filter_params_p, 
                                    &acquisition_filter_params_p, 
                                    1, 
                                    0, 
                                    &acquisition_tag_p_1);
    live_section_req = acquisition_tag_p_1;

}

void start_pes_filtering(){
//  HDIDemuxRouteXt(1, 2, PDT_SATFRONTEND, 0, CDT_DECODER, 0)
    HDIAllocatePesFilterXt(0, 1);
    HDIConfigurePesFilterXt(0, 1, 2, DMX_TEST_SUBTITLE_PID);
}

void stop_pes_filtering(){
    HDIDisablePesFilterXt(0, 1);
    HDIDeallocatePesFilterXt(0, 1);
}
