/*****************************************************************************
*  Copyright (c) 2015  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  Project Name      : Evolution CDVR Metadata
*  Task/Module Name  : CDVR
*  File Name         : cdvr_notification_hdl_db.h
*  Author            : Dilip K
*  Originated        : 14/04/2015
*
*  Description       : This file contains structure definitions and interface
*                      prototypes to manage CDVR notification handle table.
*
******************************************************************************/

#ifndef _CDVR_NH_TB_H_
#define _CDVR_NH_TB_H_

/* DBP_CDVR_NH_TB_PROPERTY_ID to hold property ids of Notification handle db */
typedef enum _dbp_cdvr_nh_tb_property_id_
{
/*  000 */ DBP_CDVR_NH_TB_PROPERTY_ID_HASHKEY = 0,          /* size: ULONG, Hask key generated for notification handle string */
/*  001 */ DBP_CDVR_NH_TB_PROPERTY_ID_NOTIFICATION_HANDLE,  /* size: DBP_CDVR_NH_TB_CHAR_VALUE, Notification handle for 
                                                                            CDVR content mapped to program id */
/*  002 */ DBP_CDVR_NH_TB_PROPERTY_ID_PROGRAM_ID,           /* size: ULONG, program unique identifier produced by DBP, 
                                                                            multiple notification handles can same program id */
/*  END */ DBP_CDVR_NH_TB_PROPERTY_ID_MAX                   /* Max Value of CDVR NH table property ID */
} DBP_CDVR_NH_TB_PROPERTY_ID;

/* DBP_CDVR_NH_TB_CHAR_VALUE to hold the value for string properties */
typedef struct _dbp_cdvr_nh_tb_char_value_
{
    ULONG   length;
    UBYTE   *char_value;                      /* buffer to hold properties like notification handle */
} DBP_CDVR_NH_TB_CHAR_VALUE;

/* DBP_CDVR_NH_TB_PROPERTY_VALUE to hold the value for DBP_CDVR_NH_TB_PROPERTY */
typedef union _dbp_cdvr_nh_tb_property_value_
{
    ULONG                       integer_value;  /* Boolean is also placed here */
    DBP_CDVR_NH_TB_CHAR_VALUE   str_value;      /* property value for properties like notification handle */
}  DBP_CDVR_NH_TB_PROPERTY_VALUE;

/* DBP_CDVR_NH_TB_PROPERTY to get/set properties for a entry */
typedef struct _dbp_cdvr_nh_tb_property_
{
  DBP_CDVR_NH_TB_PROPERTY_ID      property_id;     /* Notification handle DB Property ID */
  DBP_CDVR_NH_TB_PROPERTY_VALUE   property_value;  /* Value to hold for the above property_id */
} DBP_CDVR_NH_TB_PROPERTY;

/* DBP_CDVR_NH_TB_ELEMENT to hold the list of properties for the entry */
typedef struct _dbp_cdvr_nh_tb_element_
{
  ULONG                     num_of_properties;   /* Number of properties for the entry */
  DBP_CDVR_NH_TB_PROPERTY   *element_property;   /* element property list with the list size of 'num_of_properties' */
} DBP_CDVR_NH_TB_ELEMENT;

/******************************************************************************
*  Function Name : DBP_CDVR_NH_TB_CreateTable
******************************************************************************/
/*!
*  \brief         This API will create table and prepare statements for
*                 insertion, deletion and fetch.
*
*  \param         None
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to create
*                 DP_API_STATUS_OK      - Created successfully.
******************************************************************************/
SYSTEM_STATUS DBP_CDVR_NH_TB_CreateTable(void);

/******************************************************************************
*  Function Name : DBP_CDVR_NH_TB_InsertElement
******************************************************************************/
/*!
*  \brief         This API will insert element into notification handle
*                 table with provided properties.
*
*  \param         [in]tb_element    - Table element to be inserted
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to insert
*                 DP_API_STATUS_OK      - Inserted successfully.
******************************************************************************/
SYSTEM_STATUS DBP_CDVR_NH_TB_InsertElement(DBP_CDVR_NH_TB_ELEMENT  *tb_element);

/******************************************************************************
*  Function Name : DBP_CDVR_NH_TB_DeleteElement
******************************************************************************/
/*!
*  \brief         This API will delete elements matching element property
*                 information. Deletion based on program id property is 
*                 only supported.
*
*  \param         [in]element_property    - Elements property info of CDVR NH table.
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to delete
*                 DP_API_STATUS_OK      - Deleted successfully.
******************************************************************************/
SYSTEM_STATUS DBP_CDVR_NH_TB_DeleteElement(DBP_CDVR_NH_TB_PROPERTY  *element_property);

/******************************************************************************
*  Function Name : DBP_CDVR_NH_TB_GetElement
******************************************************************************/
/*!
*  \brief         This API will fetch element matching element property
*                 information. Fetching based on hash key property is 
*                 only supported.
*
*  \param         [in]element_property    - Elements property info of CDVR NH table.
*                 [out]tb_element    - Table element information to be fetched.
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to fetch
*                 DP_API_STATUS_OK      - Fetched successfully.
******************************************************************************/
SYSTEM_STATUS DBP_CDVR_NH_TB_GetElement(DBP_CDVR_NH_TB_PROPERTY  *element_property,
                                        DBP_CDVR_NH_TB_ELEMENT   *tb_element);

#endif /* _CDVR_NH_TB_H_ */

