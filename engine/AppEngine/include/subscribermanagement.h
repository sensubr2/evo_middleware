/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
#ifndef _SUBSCRIBERMANAGEMENT_H_
#define _SUBSCRIBERMANAGEMENT_H_
/**
 * ============================
 * subscribermanagement.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 09-09-2026
 *
 */


/* Common status codes for operation results */
typedef enum _SBS_STATUS
{
    SBS_STATUS_INVALID  = 0,
    SBS_STATUS_SUCCESS  = 1,
    SBS_STATUS_FAILED   = 2
} SBS_STATUS;

/* Failure reason codes for renewal operations */
typedef enum _RENEWAL_FAILURE_REASON
{
    RENEWAL_FAILURE_REASON_NONE                  = 0,
    RENEWAL_FAILURE_REASON_TIME_OUT              = 1,
    RENEWAL_FAILURE_REASON_NW_ILLIGITIMATE_USAGE = 2,
    RENEWAL_FAILURE_REASON_OTHERS                = 3
} RENEWAL_FAILURE_REASON;

#define RENEWAL_ERROR_CODE_LEN      64
#define RENEWAL_ERROR_DESC_LEN      256
#define RENEWAL_ERROR_LANGUAGE_LEN  4
#define RENEWAL_ACTIVATION_CODE_LEN 128

typedef struct _RENEWAL_ERROR_DESCRIPTION
{
    UBYTE language[RENEWAL_ERROR_LANGUAGE_LEN];
    UBYTE text[RENEWAL_ERROR_DESC_LEN];
} RENEWAL_ERROR_DESCRIPTION;

/* Subscription Renewal Event - matches SubscriptionRenewalEvent.java */
typedef struct _SUBSCRIPTION_RENEWAL_EVENT
{
    const RENEWAL_ERROR_DESCRIPTION *error_description;  /* Valid only during callback; count entries */
    ULONG   error_description_count;             /* Number of error descriptions */
    ULONG   activation_code_generation_date;    /* Generation date (Unix timestamp) */
    ULONG   activation_code_expiry_date;        /* Expiry date (Unix timestamp) */
    SBS_STATUS               status;             /* Renewal status */
    RENEWAL_FAILURE_REASON  failure_reason;     /* Failure reason */
    UBYTE   error_code[RENEWAL_ERROR_CODE_LEN]; /* Error code from SBS */
    UBYTE   activation_code[RENEWAL_ACTIVATION_CODE_LEN]; /* Activation code */
} SUBSCRIPTION_RENEWAL_EVENT;

/* Callback typedef for subscription renewal code listener */
typedef void (*RenewalCodeListener)(SUBSCRIPTION_RENEWAL_EVENT *event);

/* Result info for network status report operations.
 * In-memory only, not persisted over reboots - timestamp of 0 indicates the operation
 * has never been executed since the last reboot.
 *
 * Status field interpretation:
 *   - SBS_STATUS_INVALID  -> Operation not executed yet (timestamp = 0)
 *   - SBS_STATUS_SUCCESS  -> Operation completed successfully (error_code is empty)
 *   - SBS_STATUS_FAILED   -> Operation failed (error_code contains the failure reason)
 *
 * NOTE: error_code is a null-terminated C string, not space-padded. The null-terminator
 * is placed at the actual end of the string content for efficient marshalling and proper
 * length detection when accessed from external layers (e.g., JNI).
 */
typedef struct _REPORT_NETWORK_STATUS_RESULT
{
    ULONG               timestamp;      /* UNIX epoch of last ReportNetworkStatus() call, 0 = never called */
    SBS_STATUS          status;         /* Success/Failed/Invalid - use for display state */
    UBYTE               error_code[RENEWAL_ERROR_CODE_LEN];  /* Null-terminated error code/status (e.g., HTTP status, error identifier) */
} REPORT_NETWORK_STATUS_RESULT;

/* ========================== ENGAPI Functions ========================== */

/******************************************************************************/
/* Function: ENGAPISubscrMgmtRegisterRenewalCodeListener                       */
/*                                                                            */
/* Description: Register a listener callback for subscription renewal code    */
/*              events. The callback will be invoked when a renewal code      */
/*              request completes (success or failure).                       */
/*                                                                            */
/* Parameters: _in_ listener - Callback function to register (may be NULL to  */
/*                             unregister)                                    */
/*                                                                            */
/* Returns:    void                                                           */
/******************************************************************************/
void ENGAPISubscrMgmtRegisterRenewalCodeListener(_in_ RenewalCodeListener listener);

/******************************************************************************/
/* Function: ENGAPISubscrMgmtRequestRenewalCode                                */
/*                                                                            */
/* Description: Request a subscription renewal/activation code from SBS.      */
/*              This initiates an async HTTP flow: LoginAuthority followed    */
/*              by getActivationCode. Result delivered via registered         */
/*              RenewalCodeListener callback.                                 */
/*                                                                            */
/* Parameters: none                                                           */
/*                                                                            */
/* Returns:    STATUS - OK if request initiated successfully,                 */
/*                             ERROR if configuration or parameter error      */
/******************************************************************************/
STATUS ENGAPISubscrMgmtRequestRenewalCode(void);

/******************************************************************************/
/* Function: ENGAPISubscrMgmtGetReportNetworkStatusResult                     */
/*                                                                            */
/* Description: Read-only accessor for the last ReportNetworkStatus() call's   */
/*              result info. Intended to be called (via JNI) by               */
/*              epgengine's diagnostics layer.                                */
/*                                                                            */
/* Parameters: _out_ result - populated with the last call's result            */
/*                                                                            */
/* Returns:    void                                                           */
/******************************************************************************/
void ENGAPISubscrMgmtGetReportNetworkStatusResult(_out_ REPORT_NETWORK_STATUS_RESULT *result);

/* ========================== SUBSCRIBERMANAGEMENT Functions ========================== */

/******************************************************************************/
/* Function: SUBSCRIBERMANAGEMENT_Init                                        */
/*                                                                            */
/* Description: Init function                                                 */
/*                                                                            */
/* Parameters: none                                                           */
/*                                                                            */
/* Returns:    void                                                           */
/******************************************************************************/
void SUBSCRIBERMANAGEMENT_Init(void);

STATUS SUBSCRIBERMANAGEMENT_HandleRenewalHttpResponse(ULONG event, void *payload);
STATUS SUBSCRIBERMANAGEMENT_HandleNetworkHttpResponse(ULONG event, void *payload);

/******************************************************************************/
/* Function: SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM                */
/*                                                                            */
/* Description: Entry point for network status reporting. Initiates an async  */
/*              flow consisting of authentication followed by status report.  */
/*              Implements automatic retry on failure with a configurable     */
/*              maximum retry count. On completion (success or final failure),*/
/*              diagnostics are recorded via the diagnostics getter below.    */
/*              No callback or UI notification is generated by this function.*/
/*                                                                            */
/* Parameters: none                                                           */
/*                                                                            */
/* Returns:    STATUS - OK if the operation was initiated (or already in     */
/*                      progress), ERROR if preconditions are not met        */
/******************************************************************************/
STATUS SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(void);

#endif /* _SUBSCRIBERMANAGEMENT_H_ */

