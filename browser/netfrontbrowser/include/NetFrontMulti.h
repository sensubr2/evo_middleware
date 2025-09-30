#ifndef NETFRONT_MULTI_H_
#define NETFRONT_MULTI_H_

/*
  Copyright (c) NDS Limited 2007

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/******************************************************************************\
\******************************************************************************/
/*!
 * \file       NetFrontMulti.h
 * \brief      TBD
 *
 * \copydoc    NetFrontMulti
 * \addtogroup NetFrontMulti
 * \ingroup    NetFront
 *
 * \brief      TBD
 *
 *
 *    TBD 
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/


/*!
 * \typedef NetFrontItem
 *
 *    TBD
 *
 * \brief    TBD
 */
typedef struct netfront_item_{
   void                    *data;
   struct netfront_item_   *next;   
   struct netfront_item_   *previous;
   Int16										netfront_item_index;
}NetFrontItem;

/*!
 * \typedef NetFrontList
 *
 *    TBD
 *
 * \brief   TBD
 */
typedef struct netfront_list_{
   NetFrontItem  *firstItem;
   NetFrontItem  *lastItem; 
   NetFrontItem  *pItem; 
   Int32          nbItem;
}NetFrontList;


Int32 NetFrontAddInstance(NetFrontList* aList, void* anInstance);

void NetFrontRemoveInstance(NetFrontList* aList, void* anInstance);


#endif /*NETFRONT_MULTI_H_*/


/*! @} *//* end of NetFrontMulti */
