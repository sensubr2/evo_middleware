/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 3
*/

/*
FOS header file for the general helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XFIREWALL_H__
#define __NDS_OSI_XFIREWALL_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/socket.h>
#include <nds/xnet.h>

/* Definitions and types. */
/* Interface Version definitions. */
#define XFIREWALL_INTERFACE_V0    (0x00000001U)

int32_t xfirewall_initialise(const int priority);

void xfirewall_terminate(void);

void xfirewall_get_interface_versions(uint32_t *versions);

/* Table definitions. */
#define XFIREWALL_TABLE_ALL       (0U)
#define XFIREWALL_TABLE_FILTER    (1U)

/* Chain definitions. */
#define XFIREWALL_CHAIN_ALL        (0U)
#define XFIREWALL_CHAIN_INPUT      (1U)
#define XFIREWALL_CHAIN_OUTPUT     (2U)
#define XFIREWALL_CHAIN_FORWARD    (3U)

/* Target definitions. */
#define XFIREWALL_TARGET_ACCEPT    (0x01U)
#define XFIREWALL_TARGET_DROP      (0x02U)
#define XFIREWALL_TARGET_REJECT    (0x04U)

/* Criterion Selection definitions. */
#define XFIREWALL_CRITERIA_SRC_PORT           (1U)
#define XFIREWALL_CRITERIA_DST_PORT           (2U)
#define XFIREWALL_CRITERIA_SRC_ADDR           (3U)
#define XFIREWALL_CRITERIA_DST_ADDR           (4U)
#define XFIREWALL_CRITERIA_TCP_FLAGS          (5U)
#define XFIREWALL_CRITERIA_ICMP_TYPE          (6U)
#define XFIREWALL_CRITERIA_ICMPV6_TYPE        (7U)
#define XFIREWALL_CRITERIA_CONN_LIMIT         (8U)
#define XFIREWALL_CRITERIA_LOG                (9U)
#define XFIREWALL_CRITERIA_LIMIT              (10U)
#define XFIREWALL_CRITERIA_ICMP_ERROR_CODE    (11U)

/* XFirewallCriteriaPortRange structure */
typedef struct XFirewallCriteriaPortRange_cdi
{
    uint16_t  start;
    uint16_t  end;
    uint8_t   invert;
} XFirewallCriteriaPortRange;

/* XFirewallCriteriaIP structure */
typedef struct XFirewallCriteriaIP_cdi
{
    struct sockaddr_storage  ipAddr;
    uint32_t                 prefixLength;
    uint8_t                  invert;
} XFirewallCriteriaIP;

/* TCP Connection Flag definitions. */
#define XFIREWALL_TCP_FLAG_NONE    (0x0000U)
#define XFIREWALL_TCP_FLAG_SYN     (0x0001U)
#define XFIREWALL_TCP_FLAG_ACK     (0x0002U)
#define XFIREWALL_TCP_FLAG_FIN     (0x0004U)
#define XFIREWALL_TCP_FLAG_RST     (0x0008U)
#define XFIREWALL_TCP_FLAG_URG     (0x0010U)
#define XFIREWALL_TCP_FLAG_PSH     (0x0020U)
#define XFIREWALL_TCP_FLAG_ALL     (0x0040U)

/* XFirewallCriteriaTCPFlags structure */
typedef struct XFirewallCriteriaTCPFlags_cdi
{
    uint16_t  mask;
    uint16_t  flagsSet;
    uint8_t   invert;
} XFirewallCriteriaTCPFlags;

/* ICMP Packet Type definitions. */
#define XFIREWALL_ICMP_TYPE_ECHO_REQUEST    (0x0001U)
#define XFIREWALL_ICMP_TYPE_ECHO_REPLY      (0x0002U)

/* XFirewallCriteriaICMPType structure */
typedef struct XFirewallCriteriaICMPType_cdi
{
    int  type;
} XFirewallCriteriaICMPType;

/* XFirewallCriteriaICMPv6Type structure */
typedef struct XFirewallCriteriaICMPv6Type_cdi
{
    uint8_t  type;
    uint8_t  code;
} XFirewallCriteriaICMPv6Type;

/* Connection Limit definitions. */
#define XFIREWALL_CONN_LIMIT_UPTO        (0x01U)
#define XFIREWALL_CONN_LIMIT_ABOVE       (0x02U)
#define XFIREWALL_CONN_LIMIT_SRC_ADDR    (0x04U)
#define XFIREWALL_CONN_LIMIT_DST_ADDR    (0x08U)

/* XFirewallCriteriaConnLimit structure */
typedef struct XFirewallCriteriaConnLimit_cdi
{
    uint8_t  connLimitFlags;
    int      numConnections;
    uint8_t  limitMask;
} XFirewallCriteriaConnLimit;

/* Logging Prefix definitions. */
#define XFIREWALL_LOG_PREFIX_LENGTH    (29U)

/* Logging Flag definitions. */
#define XFIREWALL_LOG_FLAG_NONE                (0x0000U)
#define XFIREWALL_LOG_FLAG_LOG_TCP_SEQUENCE    (0x0001U)
#define XFIREWALL_LOG_FLAG_LOG_TCP_OPTIONS     (0x0002U)
#define XFIREWALL_LOG_FLAG_LOG_IP_OPTIONS      (0x0004U)
#define XFIREWALL_LOG_FLAG_LOG_UID             (0x0008U)

/* XFirewallCriteriaLog structure */
typedef struct XFirewallCriteriaLog_cdi
{
    char      prefix[XFIREWALL_LOG_PREFIX_LENGTH];
    uint16_t  logFlags;
} XFirewallCriteriaLog;

/* Limit Flag definitions. */
#define XFIREWALL_LIMIT_FLAG_SECOND    (0x01U)
#define XFIREWALL_LIMIT_FLAG_MINUTE    (0x02U)
#define XFIREWALL_LIMIT_FLAG_HOUR      (0x04U)
#define XFIREWALL_LIMIT_FLAG_DAY       (0x08U)

/* XFirewallCriteriaLimit structure */
typedef struct XFirewallCriteriaLimit_cdi
{
    int      rate;
    uint8_t  limitFlags;
} XFirewallCriteriaLimit;

/* ICMP Error Code definitions. */
#define XFIREWALL_ICMP_ERROR_CODE_NW_UNREACHABLE          (0U)
#define XFIREWALL_ICMP_ERROR_CODE_HOST_UNREACHABLE        (1U)
#define XFIREWALL_ICMP_ERROR_CODE_PROTOCOL_UNREACHABLE    (2U)
#define XFIREWALL_ICMP_ERROR_CODE_PORT_UNREACHABLE        (3U)
#define XFIREWALL_ICMP_ERROR_CODE_DST_NW_PROHIBITED       (9U)
#define XFIREWALL_ICMP_ERROR_CODE_DST_HOST_PROHIBITED     (10U)

/* XFirewallCriteriaICMPErrorCode structure */
typedef struct XFirewallCriteriaICMPErrorCode_cdi
{
    uint8_t  icmpErrorCode;
} XFirewallCriteriaICMPErrorCode;

/* XFirewallCriteria structure */
typedef struct XFirewallCriteria_cdi
{
    int  criteriaId;
    union
    {
        XFirewallCriteriaPortRange      portRange;
        XFirewallCriteriaIP             criteriaIP;
        XFirewallCriteriaTCPFlags       tcpFlags;
        XFirewallCriteriaICMPType       icmpType;
        XFirewallCriteriaICMPv6Type     icmpv6Type;
        XFirewallCriteriaConnLimit      connLimit;
        XFirewallCriteriaLog            criteriaLog;
        XFirewallCriteriaLimit          criteriaLimit;
        XFirewallCriteriaICMPErrorCode  icmpErrorCode;
        char                            reserved[64];
    } u;
} XFirewallCriteria;

/* TCP State definitions. */
#define XFIREWALL_STATE_TCP_NO_CHECK       (0x0000U)
#define XFIREWALL_STATE_TCP_ESTABLISHED    (0x0001U)
#define XFIREWALL_STATE_TCP_RELATED        (0x0002U)
#define XFIREWALL_STATE_TCP_INVALID        (0x0004U)

/* Protocol definitions. */
#define XFIREWALL_PROTOCOL_ANY        (0xFFFFFFFFU)
#define XFIREWALL_PROTOCOL_TCP        (0x00000001U)
#define XFIREWALL_PROTOCOL_UDP        (0x00000002U)
#define XFIREWALL_PROTOCOL_UDPLITE    (0x00000004U)
#define XFIREWALL_PROTOCOL_ICMP       (0x00000008U)
#define XFIREWALL_PROTOCOL_ESP        (0x00000010U)
#define XFIREWALL_PROTOCOL_AH         (0x00000020U)
#define XFIREWALL_PROTOCOL_SCTP       (0x00000040U)
#define XFIREWALL_PROTOCOL_ICMP_V6    (0x00000080U)

/* Interface Specification definitions. */
#define XFIREWALL_RULE_FLAG_INTERFACE_INCOMING_INVERT    (0x00000001U)
#define XFIREWALL_RULE_FLAG_INTERFACE_OUTGOING_INVERT    (0x00000002U)
#define XFIREWALL_RULE_FLAG_INTERFACE_INCOMING_ANY       (0x00000004U)
#define XFIREWALL_RULE_FLAG_INTERFACE_OUTGOING_ANY       (0x00000008U)

/* XFirewallRule structure */
typedef struct XFirewallRule_cdi
{
    uint8_t            table;
    uint16_t           chain;
    uint16_t           target;
    XNetIfName         incomingIfName;
    XNetIfName         outgoingIfName;
    uint32_t           firewallRuleFlags;
    uint16_t           family;
    uint8_t            protocol;
    uint8_t            stateCheck;
    uint16_t           numCriteria;
    XFirewallCriteria  *criteria;
} XFirewallRule;

typedef int32_t (*xfirewall_set_default_policy_fp)(uint8_t table,
                                                   uint16_t chain,
                                                   uint8_t target);

typedef int32_t (*xfirewall_append_rule_fp)(XFirewallRule * const fwRule,
                                            uint32_t * const uniqueFWID);

typedef int32_t (*xfirewall_insert_rule_before_fp)(XFirewallRule * const fwRule,
                                                   uint32_t fwRuleID,
                                                   uint32_t * const uniqueFWID);

typedef int32_t (*xfirewall_insert_rule_after_fp)(XFirewallRule * const fwRule,
                                                  uint32_t fwRuleID,
                                                  uint32_t * const uniqueFWID);

typedef int32_t (*xfirewall_delete_rule_fp)(uint32_t fwRuleID);

typedef int32_t (*xfirewall_delete_all_fp)(uint8_t table,
                                           uint16_t chain,
                                           uint8_t target);

/* Feature definitions. */
#define XFIREWALL_FEATURE_TABLE_FILTER    (0x00000001U)

/* XFirewallInterfaceV0 structure */
typedef struct XFirewallInterfaceV0_cdi
{
    uint32_t                         features;
    xfirewall_set_default_policy_fp  setDefaultPolicy;
    xfirewall_append_rule_fp         appendRule;
    xfirewall_insert_rule_before_fp  insertRuleBefore;
    xfirewall_insert_rule_after_fp   insertRuleAfter;
    xfirewall_delete_rule_fp         deleteRule;
    xfirewall_delete_all_fp          deleteAll;
} XFirewallInterfaceV0;

void xfirewall_get_interface(uint32_t interfaceVersion,
                             void *ptrInterface);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XFIREWALL_H__ */
/* End of File. */
