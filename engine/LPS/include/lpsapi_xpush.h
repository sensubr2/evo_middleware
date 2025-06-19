/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : LPS
 *       File Name    : lpsapi_xpush.h
 *       Author       : Shrinivas Kamath M
 *       Created      : 05/23/2014 01:43:02 PM
 *       Originated   : AppEngine, xtvpush.h
 *       Description  : Xpush header file.
 *
 ******************************************************************************/

#ifndef _LPSAPI_XPUSH_H_
#define _LPSAPI_XPUSH_H_

#define EMM_GROUP_TYPE_PUSH                 (0x02)

#define EMM_PUSH_CODE_CONTENT_DELETE        (0x01)
#define EMM_PUSH_CODE_SIGN_UP_DELETE        (0x02)
#define EMM_PUSH_CODE_SIGN_UP_JOIN          (0x04)

typedef struct _EMM_PUSH_PAYLOAD_
{
    ULONG           emm_id;                 /*<! EMM id, a unique id  */
    UBYTE           code;                   /*<! Code signifies what EMM does (Book / Delete / DeleteAll) */
    ULONG           ucrid;                  /*<! CRID for delete XPUSH EMM */
    ULONG           group_id;               /*<! */
    UBYTE           group_type;             /*<! */
    ULONG           group_name_length;      /*<! */
    UBYTE          *group_name;             /*<! */
} EMM_PUSH_PAYLOAD;

typedef struct _XPUSH_BLOCK_EMM_INFO
{
    UBYTE           action_type;
    UBYTE           message_id;
    NDS_TIME        block_start_time;
    NDS_TIME        block_end_time;
} XPUSH_BLOCK_EMM_INFO;

/*! \brief  : General check to determine if XPUSH is enabled before parsing
 *            XPUSH EMM's. Presently this call only checks if N/W Quota is
 *            available.
 *
 * \param   : None
 *
 * \retVal  : BOOLEAN    : TRUE     - If XPUSH is enabled.
 *                         FALSE    - If xpush is not enabled.
 */
BOOLEAN LPS_API_IsXpushEnabled( void );

/*! \brief  : Process XPUSH EMM (BOOK / DELETE specific / DELETE ALL).
 *
 * \param   : payload   : byte stream with XPUSH EMM payload.
 *
 * \retVal  : STATUS    : OK    - XPUSH EMM is processed successfully.
 */
STATUS LPS_API_XPUSH_ProcessEMMPushRequest(_in_ UBYTE *payload);

#ifndef FEATURE_TARGETTED_PUSH
/*! \brief  : New CRID acquired, book for XPUSH.
 *
 * \param   : payload   : payload withy information about new XPUSH CRID.
 *
 * \retVal  : STATUS    : OK    - XPUSH block purchase EMM is processed.
 */
STATUS LPS_API_XPUSH_CridHandler(_in_ const void *payload);
#endif

/*! \brief  : Delete a XPUSH content & add push message / EMM to processed list.
 *
 * \param   : push_message  : EMM for XPUSH delete.
 *            xtv_locator   : XPUSH content to be deleted.
 *
 * \retVal  : STATUS    : OK    - XPUSH block purchase EMM is processed.
 */
XSTATUS LPS_API_XpushContentDelete(_in_ EMM_PUSH_PAYLOAD push_message,
                        _in_ LOCATOR *xtv_locator);

/*! \brief  : Check if XPUSH EMM is already processed.
 *
 * \param   : emm_id    : XPUSH EMM id.
 *
 * \retVal  : BOOLEAN   : TRUE  - XPUSH is already processed.
 *                        FALSE - XPUSH is not processed yet.
 */
BOOLEAN LPS_API_IsXpushEMMProcessed(ULONG emm_id);

/*! \brief  : Parse XPUSH EMM byte data array.
 *
 * \param   : [in]  payload      : XPUSH EMM byte data array.
 *            [out] push_message : Parsed XPUSH EMM in structured form.
 *
 * \retVal  : BOOLEAN   : OK    - XPUSH EMM was parsed successfully.
 *                        ERROR - Error encountered during XPUSH EMM parsing.
 */
STATUS LPS_API_ParseXpushEMM(_in_ UBYTE * payload, _out_ EMM_PUSH_PAYLOAD* push_message);

/*! \brief  : Check if XPUSH event can be deleted.
 *
 * \param   : [in]  xtv_locator  : locator of the event to be deleted.
 *            [in]  push_message : Parsed XPUSH EMM in structured form.
 *
 * \retVal  : XSTATUS   : OK    - success in checking if XPUSH event can be deleted.
 *                        ERROR - Failure in checking if XPUSH event can be deleted.
 */
XSTATUS LPS_API_IsXPushEventDeleteCriteriaMet(_in_ EMM_PUSH_PAYLOAD push_message,
    _in_ LOCATOR *xtv_locator, _out_ BOOLEAN *allow_delete);

#endif /* _LPSAPI_XPUSH_H_ */
