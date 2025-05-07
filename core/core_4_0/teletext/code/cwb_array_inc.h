#ifndef  _CWB_ARRAY_INC_H_
#define  _CWB_ARRAY_INC_H_

/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
** PROJECT   	:
** PACKAGE  	:
**
** COMPONENT	: CWB
** IDENTIFIER	:
**
** CREATION 	:
** AUTHOR	    :
**
** DESCRIPTION	: 
**           Declaration privee des tableaux dynamiques
*/

/*!
 * \addtogroup CWB (Common Web Browser)
 *           
 * 
 * @{
 */
/******************************************************************************\
\******************************************************************************/
 
#ifndef _CWB_array_inc_h
#define _CWB_array_inc_h


#include <stdio.h>
#include <string.h>
#include "cwb_friend.h"
#include "cwb_array.h"


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayResize()
 */
/*!
 *    Cette fonction permet d'augmenter la taille d'un tableau. L'augmentation de
 *    la taille s'effectue suivant plusieurs criteres:
 *    - Lorsque le tableau n'est constitue que d'un bloc, la taille du bloc est
 *    multipliee par 2 et plafonee a la taille definie par la valeur
 *    CWB_ARRAY_BLOC_SIZE_MAX.
 *    - Lorsque le tableau est constitue d'au moins un bloc limite par la valeur
 *    CWB_ARRAY_BLOC_SIZE_MAX, un nouveau bloc de taille maximum est ajoute.
 *    
 *    Attention: Cette fonction ne peut etre appele que si le premier bloc est
 *    deja alloue.
 *    
 *
 * \brief    augmente la taille d'un tableau dynamique 
 *
 * \param    anId 
 *             Identificateur du tableau dynamique.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_ALLOC 
 *             Allocation impossible.
 * \li       CWB_BAD_FREE 
 *             Liberation impossible.
 * \li       CWB_BAD_USE 
 *             Le tableau est interdit a le reallocation.
 * 
 */
/******************************************************************************\
\******************************************************************************/
 
 
CWB_Error CWB_arrayResizeDebug(char *module,char *file,int line,
              CWB_ArrayId         anId
             );

CWB_Error CWB_arrayResize(
              CWB_ArrayId           anId
             );

#endif

#endif /*_CWB_ARRAY_INC_H_*/
/*! @} */
