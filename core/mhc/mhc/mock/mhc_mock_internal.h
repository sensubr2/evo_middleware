

#ifndef __INC_MHC_MOCK_INTERNAL__
#define __INC_MHC_MOCK_INTERNAL__

/*****************************************************************************
*                               Defines Area                             *
*****************************************************************************/

/*****************************************************************************
*                               Enumaration Area                             *
*****************************************************************************/


/*****************************************************************************
*                               Structure Area                               *
*****************************************************************************/

/*****************************************************************************
*                               Extern variable                              *
*****************************************************************************/


/*****************************************************************************
*                               MACROS                                       *
*****************************************************************************/


/*****************************************************************************
*                               Function Prototypes                          *
*****************************************************************************/


void MHC_MOCK_CUnitTestCompleted(void);

STATUS MHC_MOCK_PMT_SendUpdate(
                ULONG           media_conn,
                ULONG           media_conn_type,
                uint16_t        pmt_data_length,
                uint8_t *       pmt_data,
                uint8_t         pmt_version);
STATUS MHC_MOCK_MC_SendUpdate (
                ULONG   xconnection,
                ULONG   xconn_type,
                ULONG   new_state );

/**
 * @brief Initialise mock interfaces based on current profile(evolution/fusion).
 */
void MHC_MOCK_Init(void);

/**
 * @brief Terminate mock interfaces.
 */
void MHC_MOCK_Term(void);
void CoreDebug(const char *msg_str, ...);
void OSTimeDly(USHORT ticks);

#endif /* __INC_MHC_MOCK_INTERNAL__ */
