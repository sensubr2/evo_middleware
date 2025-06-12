/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  parser utils
 *  File Name           :  parser.c
 *  Author              :  Babu Shanmugam
 *  Originated          :  28, July, 2009
 *
 *  Description         :  General demux program
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "shim_parser.h"
#include "shim_parser_priv.h"

Malloc     fn_Malloc = NULL;
ReAlloc fn_ReAlloc = NULL;
Free    fn_Free = NULL;
#ifdef FLV_PARSER
extern struct parser_registry_ctrl_t flv_demux_ctrl;
#endif
#ifdef MP4_PARSER
extern struct parser_registry_ctrl_t mp4_demux_ctrl;
#endif
#ifdef ASF_PARSER
extern struct parser_registry_ctrl_t asf_demux_ctrl;
#endif
#ifdef MATROSKA_PARSER
extern struct parser_registry_ctrl_t matroska_demux_ctrl;
#endif
struct parser_registry_ctrl_t *parser_registry[] = {
#ifdef FLV_PARSER
    &flv_demux_ctrl,
#endif
#ifdef MP4_PARSER
    &mp4_demux_ctrl,
#endif
#ifdef ASF_PARSER
    &asf_demux_ctrl,
#endif
#ifdef MATROSKA_PARSER
    &matroska_demux_ctrl,
#endif    
    /* Last value should be NULL, to ensure we do not get
     * into infinite loop*/
    NULL
};

void PARSER_FREE(void *ptr)
{
    LOG_FN_ENTRY();
    if(NULL != fn_Free)
    {
        if(NULL != ptr)
        {
            (*fn_Free)(ptr);
        }
    }
    else
    {
        /* TODO: what to do? use the default malloc?
         * The problem in using the default malloc is, if we allocate memory
         * from default malloc and then if mem functions are registered, we
         * try to free them using the registered free function. Which is bad programming */
        LOG_ERROR("fn_Free is NULL, initialise it using shim_parser_register_mem_functions\n");
    }
    LOG_FN_EXIT();
}

void* PARSER_REALLOC(void *ptr, size_t size)
{
    void *new_ptr = NULL;
    LOG_FN_ENTRY();    
    if(NULL != fn_ReAlloc)
    {        
        new_ptr = (*fn_ReAlloc)(ptr, size);
    }
    else
        LOG_ERROR("fn_ReAlloc is NULL, initialise it using shim_parser_register_mem_functions\n");
    LOG_FN_EXIT();    
    return new_ptr;
}

void* PARSER_MALLOC(size_t size)
{
    LOG_FN_ENTRY();
    if(NULL != fn_Malloc)
    {
        void *ptr;
        if(size < 8)
            size = 8;
        ptr = (*fn_Malloc)(size);
        if(NULL == ptr)
            LOG_ERROR("Unable to allocate '%u' bytes of memory", size);
        LOG_FN_EXIT();
        return ptr;
    }

    LOG_ERROR("fn_Malloc is NULL, initialise it using shim_parser_register_mem_functions\n");
    LOG_FN_EXIT();
    return NULL;
}

void shim_parser_register_mem_functions(Malloc m_malloc, ReAlloc m_realloc, Free m_free)
{
    if(NULL == fn_Malloc)
    {
        fn_Malloc = m_malloc;
    }
    if(NULL == fn_ReAlloc)
        fn_ReAlloc = m_realloc;
    if(NULL == fn_Free)
        fn_Free = m_free;

}
/****************************************************************************/
/*  FUNCTION    :   shim_parser_probe()                                     */
/*  DESCRIPTION :   Probes in our list                                      */
/*                                                                          */
/*  INPUTS      :   filename - the input filenaem                           */
/*                  data - some initial data                                */
/*                  len  - the data len                                     */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   Probed Successfully                                     */
/*                      NULL - Failure                                      */
/*                     the mime - The mime of the successfully probed       */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
char *shim_parser_probe(const char *filename, const char *data, int len, const char *mime){
    struct parser_registry_ctrl_t **prc = parser_registry;
    char *retval = NULL;

    LOG_FN_ENTRY();
    LOG_INFO("filename : %s", filename);

    while(*prc){
        if((*prc)->probe && (*prc)->probe(data, len) == 0){
            if(strcmp(mime, (*prc)->mime) == 0){
                retval = (*prc)->mime;
                break;
            }
        }
        prc++;
    }
    LOG_FN_EXIT();
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :   shim_parser_init_ctxt()                                 */
/*  DESCRIPTION :   Initializes the parser session context                  */
/*                                                                          */
/*  INPUTS      :   char *mime                                              */
/*  OUTPUTS     :   int *p_ctxt                                             */
/*  RETURNS     :   Context initialization OK                               */
/*                      0 - Success.                                        */
/*                     -errno - Error                                       */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
int shim_parser_init_ctxt(int *p_ctxt, const char *filename, const char *mime){
    struct parser_context_t *ctxt = 0x0;
    int rc = 0;

    LOG_FN_ENTRY();
    LOG_INFO("mime : %s", mime);

    ctxt = PARSER_MALLOC(sizeof(struct parser_context_t));
    if(!ctxt)
    {
        LOG_ERROR("Error allocating context memory");
        LOG_FN_EXIT();
        return -ENOMEM;
    }

    memset(ctxt, 0, sizeof(struct parser_context_t));
    do{
        struct parser_registry_ctrl_t **prc = parser_registry;

        while(*prc){
            /*printf("parser->mime = %s, mime = %s\n", (*prc)->mime, mime);*/
            if(strstr(mime, (*prc)->mime)){
                break;
            }
            prc++;
        }
        if(*prc){
            ctxt->dmx = *prc;
        }else{
            LOG_ERROR( "No demuxer found for %s", mime);
            rc = -2;
            break;
        }
        if(ctxt->dmx->init(&ctxt->parser_ctxt, (char*)filename) != 0){
            LOG_ERROR( "demux program init failed");
            rc = -2;
            break;
        }
    }while(0);

    if(rc == -2){
        rc++;
    }
    if(rc == -1){
        PARSER_FREE(ctxt);
        LOG_FN_EXIT();
        return -EAGAIN;
    }
    ctxt->parser_state = PARSER_STATE_INIT;
    *p_ctxt = (int)ctxt;
    LOG_FN_EXIT();
    return 0;
}

/****************************************************************************/
/*  FUNCTION    :   shim_parser_shutdown()                                  */
/*  DESCRIPTION :   Memory assigned to the buffers are freed up.            */
/*                                                                          */
/*  INPUTS      :   int *p_ctxt                                             */
/*  OUTPUTS     :   NONE                                                    */
/*  RETURNS     :   Context Shutdown OK                                     */
/*                      0 - Success.                                        */
/*                     -errno - Error                                       */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
void shim_parser_shutdown(int *p_ctxt){
    struct parser_context_t *ctxt = (struct parser_context_t *)*p_ctxt;
    int ret = 0;
    LOG_FN_ENTRY();
    if(!ctxt)
    {
        LOG_ERROR("ctxt is NULL");
        LOG_FN_EXIT();
        return;
    }

    *p_ctxt = 0;
    ret = ctxt->dmx->shutdown(&ctxt->parser_ctxt);
    if(0 != ret)
    {
        LOG_ERROR("shutdown() failed with error code : %d", ret);
    }

    PARSER_FREE(ctxt);
    LOG_FN_EXIT();
    return;
}


/*******************************************************************************/
/*  FUNCTION    :   shim_parser_register_ip_proto()                            */
/*  DESCRIPTION :   Registers the input protocol to the selected demultiplexer */
/*                                                                             */
/*  INPUTS      :   int p_ctxt                                                 */
/*  OUTPUTS     :   struct demux_input_proto *is                               */
/*  RETURNS     :                                                              */
/*                      0 - Success.                                           */
/*                     -errno - Error                                          */
/*                                                                             */
/*  NOTES       :   None.                                                      */
/*******************************************************************************/
int shim_parser_register_ip_proto(int p_ctxt, const struct demux_input_proto *is){
    struct parser_context_t *ctxt = (struct parser_context_t *)p_ctxt;
    int rc = 0;


    LOG_FN_ENTRY();
    if(!ctxt)
    {
        LOG_ERROR("ctxt is NULL");
        LOG_FN_EXIT();
        return -EFAULT;
    }
    do{
        if((ctxt->parser_state > PARSER_STATE_INIT)){
            ctxt->parser_state = (ctxt->parser_state > PARSER_STATE_READY)?
                ctxt->parser_state:
                PARSER_STATE_READY;
            break;
        }else if(ctxt->parser_state == PARSER_STATE_INIT){
            ctxt->parser_state = PARSER_STATE_IP_REGISTERED;
        }else{
            LOG_ERROR( "parser context is not initialised");
            rc = -EACCES;
            break;
        }
        if(ctxt->dmx->register_input_proto)
            rc = ctxt->dmx->register_input_proto(ctxt->parser_ctxt,  is);
    }while(0);
    LOG_FN_EXIT();
    return rc;
}


/*******************************************************************************/
/*  FUNCTION    :   shim_parser_register_op_proto()                            */
/*  DESCRIPTION :   Registers the output protocol to the selected demultiplexer*/
/*                                                                             */
/*  INPUTS      :   int p_ctxt                                                 */
/*  OUTPUTS     :   struct demux_input_proto *os                               */
/*  RETURNS     :                                                              */
/*                      0 - Success.                                           */
/*                     -errno - Error                                          */
/*                                                                             */
/*  NOTES       :   None.                                                      */
/*******************************************************************************/
int shim_parser_register_op_proto(int p_ctxt, const struct demux_output_proto *os){
    struct parser_context_t *ctxt = (struct parser_context_t *)p_ctxt;
    int rc = 0;

    LOG_FN_ENTRY();
    if(!ctxt)
    {
        LOG_ERROR("ctxt is NULL");
        LOG_FN_EXIT();        
        return -EFAULT;
    }

    do{
        if((ctxt->parser_state > PARSER_STATE_INIT)){
            ctxt->parser_state = (ctxt->parser_state > PARSER_STATE_READY)?
                ctxt->parser_state:
                PARSER_STATE_READY;
        }else if(ctxt->parser_state == PARSER_STATE_INIT){
            ctxt->parser_state = PARSER_STATE_OP_REGISTERED;
        }else{
            LOG_ERROR( "parser context is not initialised");
            rc = -EACCES;
            break;
        }
        if(ctxt->dmx->register_output_proto)
            rc = ctxt->dmx->register_output_proto(ctxt->parser_ctxt,  os);
        else
            rc = -ENOSYS;

        if(rc != 0){
            LOG_ERROR( "dmx_register_output_proto failed");
            break;
        }
    }while(0);

    LOG_FN_EXIT();
    return rc;
}

/*******************************************************************************/
/*  FUNCTION    :   shim_parser_get_hdr_info()                                 */
/*  DESCRIPTION :   This function gives the media header information           */
/*                                                                             */
/*  INPUTS      :   int p_ctxt                                                 */
/*  OUTPUTS     :   struct media_hdr_info_s *out_hdr                           */
/*                  bool *out_status                                           */
/*  RETURNS     :                                                              */
/*                      0 - if the call is successull                          */
/*                      -Errno - if the call failed                            */
/*                                                                             */
/*  NOTES       :   None.                                                      */
/*******************************************************************************/
int shim_parser_get_hdr_info(int p_ctxt, bool *out_status, struct media_hdr_info_s *out_hdr){
    struct parser_context_t *ctxt = (struct parser_context_t *)p_ctxt;
    int rc = 0;

    LOG_FN_ENTRY();
    *out_status = 0;
    if(!ctxt)
    {
        LOG_ERROR("ctxt is NULL");
        LOG_FN_EXIT();
        return -EFAULT;
    }
    do{
        if(!(ctxt->parser_state & PARSER_STATE_READY)){
            LOG_ERROR( "parser context is not ready");
            break;
        }
        if(ctxt->dmx->get_hdr_info){
            *out_status = ctxt->dmx->get_hdr_info(ctxt->parser_ctxt, out_hdr);
            if(*out_status){
                ctxt->parser_state = PARSER_STATE_HDR_OBTAINED;
            }
        }else{
            LOG_ERROR( "No system implementated for this feature\n");
            rc = -ENOSYS;
        }

    }while(0);

    LOG_FN_EXIT();
    return rc;
}

/*******************************************************************************/
/*  FUNCTION    :   shim_parser_select_track()                                 */
/*  DESCRIPTION :   This function enable the preferred AV selection            */
/*                                                                             */
/*  INPUTS      :   int p_ctxt                                                 */
/*                  int track_type ( TRACK_TYPE_* )                            */
/*                  int track_id                                               */
/*  OUTPUTS     :   None                                                       */
/*  RETURNS     :                                                              */
/*                      0 - If the call is successfull                         */
/*                      -Errno - If the call failed                            */
/*                                                                             */
/*  NOTES       :   None.                                                      */
/*******************************************************************************/
int shim_parser_select_track(int p_ctxt, int track_type, int track_id, int enable_disable){
    struct parser_context_t *ctxt = (struct parser_context_t *)p_ctxt;
    bool rc = 0;

    LOG_FN_ENTRY();
    if(!ctxt)
    {
        LOG_ERROR("ctxt is NULL");
        LOG_FN_EXIT();
        return -EFAULT;
    }
    do{
        if(!(ctxt->parser_state & PARSER_STATE_HDR_OBTAINED)){
            LOG_ERROR( "parser context is not ready");
            break;
        }
        if(ctxt->dmx->select_track)
            rc = ctxt->dmx->select_track(ctxt->parser_ctxt, track_type, track_id, enable_disable);
        else{
            LOG_ERROR( "Not able to select track\n");
            rc = -ENOSYS;
        }
    }while(0);

    LOG_FN_EXIT();
    return rc;
}

/*******************************************************************************/
/*  FUNCTION    :   shim_parser_get_chunk_info()                               */
/*  DESCRIPTION :   If there is a demux algorithm for the passed               */
/*                  data the appropriate demux algorithm is assigned           */
/*  INPUTS      :   int p_ctxt, char *data, len                                */
/*  OUTPUTS     :   NONE                                                       */
/*  RETURNS     :   Parser demux OK                                            */
/*                      0 - Success.                                           */
/*                     -1 - Error                                              */
/*                                                                             */
/*  NOTES       :   None.                                                      */
/*******************************************************************************/
int shim_parser_get_chunk_info(int p_ctxt, enum which_chunk wc,
        struct parser_chunk_info *chunk_info){
    struct parser_context_t *ctxt = (struct parser_context_t *)p_ctxt;
    int rc = 0;

    LOG_FN_ENTRY();
    if(!ctxt){
        LOG_ERROR("ctxt is NULL");
        LOG_FN_EXIT();
        return -EFAULT;
    }

    do{
        if((ctxt->parser_state < PARSER_STATE_READY)){
            LOG_ERROR( "parser context is not ready");
            rc = -EACCES;
            break;
        }

        if(!ctxt->dmx->get_chunk_info){
            LOG_ERROR( "Looks like there is no get_chunk_info"
                    " algorithm written for the passed mime");
            rc = -ENOSYS;
        }else
            rc = ctxt->dmx->get_chunk_info((int)ctxt->parser_ctxt, wc, chunk_info);
    }while(0);

    LOG_FN_EXIT();
    return rc;
}


/*******************************************************************************/
/*  FUNCTION    :   shim_parser_demux()                                        */
/*  DESCRIPTION :   If there is a demux algorithm for the passed               */
/*                  data the appropriate demux algorithm is assigned           */
/*  INPUTS      :   int p_ctxt, char *data, len                                */
/*  OUTPUTS     :   NONE                                                       */
/*  RETURNS     :   Parser demux OK                                            */
/*                      0 - Success.                                           */
/*                     -1 - Error                                              */
/*                                                                             */
/*  NOTES       :   None.                                                      */
/*******************************************************************************/
int shim_parser_demux(int p_ctxt, const char *data, int len){
    struct parser_context_t *ctxt = (struct parser_context_t *)p_ctxt;
    int rc = 0;


    LOG_FN_ENTRY();
    if(!ctxt)
    {
        LOG_ERROR("ctxt is NULL");
        LOG_FN_EXIT();
        return -EFAULT;
    }

    do{
        if((ctxt->parser_state < PARSER_STATE_READY)){
            LOG_ERROR( "parser context is not ready");
            rc = -EACCES;
            break;
        }

        if(!ctxt->dmx->demux){
            LOG_ERROR( "Looks like there is no demux "
                    "algorithm written for the passed mime");
            rc = -ENOSYS;
        }else
        {
            rc = ctxt->dmx->demux(ctxt->parser_ctxt, (unsigned char *)data, len);
        }
    }while(0);

    LOG_FN_EXIT();
    return rc;
}

int  shim_parser_handle_error(int p_ctxt, int64_t new_offset)
{
    struct parser_context_t *ctxt = (struct parser_context_t *)p_ctxt;
    int rc = 0;

    LOG_FN_ENTRY();
    LOG_INFO("p_ctxt = 0x%x, seek_secs = %d\n", p_ctxt, new_offset);
    if(!ctxt)
    {
        LOG_ERROR("ctxt is NULL\n");
        LOG_FN_EXIT();
        return -EFAULT;
    }
    do{
        if(!(ctxt->parser_state & PARSER_STATE_HDR_OBTAINED)){
            LOG_ERROR( "parser context is not ready\n");
            rc = -EACCES;
            break;
        }
        if((ctxt->parser_state < PARSER_STATE_READY)){
            LOG_ERROR( "parser context is not ready %d", ctxt->parser_state);
            rc = -EACCES;
            break;
        }

        if(!ctxt->dmx->error_recovery){
            LOG_ERROR(
                    "Looks like there is not demux algorithm written for the passed mime\n");
            rc = -ENOENT;
        }else
            if(ctxt->dmx->error_recovery)
                rc = ctxt->dmx->error_recovery(ctxt->parser_ctxt, new_offset);
            else
                rc = -ENOSYS;
        if(rc != 0){
            LOG_ERROR( "dmx_seek failed");
            break;
        }
    }while(0);

    LOG_FN_EXIT();
    return rc;
}
/*******************************************************************************/
/*  FUNCTION    :   shim_parser_seek()                                         */
/*  DESCRIPTION :   If there is a seek algorithm for the passed AV             */
/*                  format the appropriate seek algorithm is assigned          */
/*  INPUTS      :   int p_ctxt, int seek_secs                                  */
/*  OUTPUTS     :   NONE                                                       */
/*  RETURNS     :   SEEK OK                                                    */
/*                      0 - Success.                                           */
/*                     -errno - Error                                          */
/*                                                                             */
/*  NOTES       :   None.                                                      */
/*******************************************************************************/
int shim_parser_seek(int p_ctxt, int seek_milli_secs, int track_id){
    struct parser_context_t *ctxt = (struct parser_context_t *)p_ctxt;
    int rc = 0;

    LOG_FN_ENTRY();
    LOG_INFO("p_ctxt = 0x%x, seek_secs = %d\n", p_ctxt, seek_milli_secs);
    if(!ctxt){
        LOG_ERROR( "ctxt is NULL\n");
        LOG_FN_EXIT();
        return -EFAULT;
    }
    do{
        if(!(ctxt->parser_state & PARSER_STATE_HDR_OBTAINED)){
            LOG_ERROR( "parser context is not ready\n");
            rc = -EACCES;
            break;
        }
        if((ctxt->parser_state < PARSER_STATE_READY)){
            LOG_ERROR( "parser context is not ready %d", ctxt->parser_state);
            rc = -EACCES;
            break;
        }

        if(!ctxt->dmx->seek){
            LOG_ERROR(
                    "Looks like there is not demux algorithm written for the passed mime\n");
            rc = -ENOENT;
        }else
            if(ctxt->dmx->seek)
                rc = ctxt->dmx->seek(ctxt->parser_ctxt, seek_milli_secs, track_id);
            else
                rc = -ENOSYS;
        if(rc != 0){
            LOG_ERROR( "dmx_seek failed");
            break;
        }
    }while(0);

    LOG_FN_EXIT();
    return rc;
}

