#ifndef  _CWB_ARRAY_H_
#define  _CWB_ARRAY_H_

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
**           Declaration d'un type "Tableau dynamique"
*/

/*! 
 * \addtogroup CWB (Common Web Browser)
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/

#ifndef _CWB_array_h
#define _CWB_array_h

#include "cwb_friend.h"
#include "cwb_error.h"

#ifndef _CWB_Status
#define _CWB_Status
typedef Boolean CWB_Status;
#endif

/*
   Les tableau dynamique sont construits de la maniere suivante:
   -------------------
   |                 |       L'entete du tableau contient des informations
   | CWB_ArrayHeader |---.   generale comme le nombre de place allouee, le
   |                 |   |   nombre d'element qu'il contient, le tableau
   -------------------   |   peut-il etre agrandi, etc...
                         V
                      -----------------   -----------------
                      |               |   |               |
                      | CWB_ArrayBloc |-->| CWB_ArrayBloc |--> ...
                      |               |   |               |
                      -----------------   -----------------
   Les donnees du tableau sont contenues dans des blocs. La taille des blocs
   est limitee par la valeur "CWB_ARRAY_BLOC_SIZE_MAX". Chaque bloc constitue
   un petit tableau contenant une parties des elements du tableau complet. Les
   blocs sont chaines en eux.
   Lorsque qu'un element est ajoute, insere ou supprime dans le tableau, les
   elements du tableau sont reordonnes au sein des blocs afin d'eliminer
   l'apparition eventuel de trou. Les elements sont reperes par leur position
   dans le tableau. Ainsi, la suppression d'un element entraine, pour tous
   ceux situes apres, un decalage de leur position.
*/


/******************************************************************************\
\******************************************************************************/
/*!
 * \typedef  CWB_ArrayBloc 
 *
 *           Ce type represente un entete de tableau dynamique.
 *           
 *
 * \brief    entete d'un bloc de case de tableau dynamique 
 *
 * \param    nbElts 
 *             Nombre d'elements dans le tableau.
 * \param    nbSpaces 
 *             Nombre de places allouees dans le bloc du tableau.
 * \param    tabElt 
 *             Tableau des elements.
 * 
 */
/******************************************************************************\
\******************************************************************************/

typedef struct _CWB_ArrayBloc {
   Card16                  nbElts;
   Card16                  nbSpaces;
   struct _CWB_ArrayBloc  *next;
   Void                   *tabElt;
} CWB_ArrayBloc;

#define CWB_NULL_ARRAY_BLOC (CWB_ArrayBloc *) NULL
	/**< Pointeur nul sur un bloc. */

#define CWB_ARRAY_BLOC_SIZE_MAX (2048)
	/**< Taille maximum d'un bloc de tableau. */

#define SIZE_HEADER_BLOC (sizeof(CWB_ArrayBloc) - sizeof(Void *))
	/**< Taille de l'entete d'un bloc de tableau dynamique. */


/******************************************************************************\
\******************************************************************************/
/*!
 * \typedef  CWB_ArrayHeader 
 *
 *           Ce type represente un entete de tableau dynamique.
 *           
 *
 * \brief    entete d'un tableau dynamique 
 *
 * \param    flag 
 *             Champ de bits:
 *             - Le bit 0 indique si le tableau peut etre agrandi dynamiquement ou pas.
 *             - Le bit 1 indique si l'entete du tableau a ete allouee dynamiquement ou
 *             pas.
 * \param    eltSize 
 *             Taille d'un element.
 * \param    nbElts 
 *             Nombre d'elements dans le tableau.
 * \param    nbSpaces 
 *             Nombre de places allouees dans le tableau.
 * \param    tabBloc 
 *             Tableau des blocs constituant le tableau.
 * 
 */
/******************************************************************************\
\******************************************************************************/

typedef struct _CWB_ArrayHeader {
   Bit8            flag;
   Card16          eltSize;
   Card16          nbElts;
   Card16          nbSpaces;
   CWB_ArrayBloc  *tabBloc;
} CWB_ArrayHeader;

/* Masques permettant d'analyser le contenu du champ "flag":
   - CWB_ARRAY_DYNAMIC_MASK      : indique si le tableau peut etre agrandi;
   - CWB_ARRAY_ALLOC_HEADER_MASK : indique si l'entete a ete allouee.
   - CWB_ARRAY_NO_FREE_MASK      : indique que le tableau ne doit pas etre
                                   desalloue a sa destruction.
*/
#define CWB_ARRAY_DYNAMIC_MASK         ((unsigned int)1 << (unsigned int)0)
#define CWB_ARRAY_ALLOC_HEADER_MASK    ((unsigned int)1 << (unsigned int)1)
#define CWB_ARRAY_NO_FREE_MASK         ((unsigned int)1 << (unsigned int)2)

#define CWB_SET_ARRAY_NO_FREE(anArrayId) \
        ((anArrayId)->flag |= CWB_ARRAY_NO_FREE_MASK)
	/**< Macro d'affectation des masques. */
#define CWB_SET_ARRAY_FREE(anArrayId) \
        ((anArrayId)->flag &= ~CWB_ARRAY_NO_FREE_MASK)
#define CWB_SET_ARRAY_ALLOC_HEADER(anArrayId) \
        ((anArrayId)->flag |= CWB_ARRAY_ALLOC_HEADER_MASK)
#define CWB_SET_ARRAY_NO_ALLOC_HEADER(anArrayId) \
        ((anArrayId)->flag &= ~CWB_ARRAY_ALLOC_HEADER_MASK)
#define CWB_SET_ARRAY_DYNAMIC(anArrayId) \
        ((anArrayId)->flag |= CWB_ARRAY_DYNAMIC_MASK)
#define CWB_SET_ARRAY_NO_DYNAMIC(anArrayId) \
        ((anArrayId)->flag &= ~CWB_ARRAY_DYNAMIC_MASK)

/* Taille limite des tableau:
   - CWB_ARRAY_MAX_SIZE_ELEMENT : taille maximum d'un element;
   - CWB_ARRAY_MAX_NB_ELEMENT   : nombre maximum d'element.
*/
#define CWB_ARRAY_MAX_SIZE_ELEMENT     2047 /*255 */
#define CWB_ARRAY_MAX_NB_ELEMENT       65535


/******************************************************************************\
\******************************************************************************/
/*!
 * \typedef  CWB_ArrayId 
 *
 *           Ce type represente un identificateur d'entete de tableau dynamique.
 *           
 *
 * \brief    identificateur d'un entete d'un tableau dynamique 
 *
 * 
 */
/******************************************************************************\
\******************************************************************************/

typedef CWB_ArrayHeader *CWB_ArrayId;

#define CWB_NULL_ARRAY_ID (CWB_ArrayId) NULL
	/**< Pointeur nul sur un tableau dynamique. */


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayCreate()
 */
/*!
 *    Cette fonction permet de creer un tableau dynamique.
 *    
 *
 * \brief    cree un tableau dynamique 
 *
 * \param    anId 
 *             le dynamic array qui a ete cree
 * \param    anEltSize 
 *             Taille d'un element.
 * \param    aNbElts 
 *             Nombre d'element prevu initialement.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_ALLOC 
 *             Allocation impossible.
 * \li       CWB_BAD_VALUE 
 *             La taille des elements est superieur a
 *             CWB_ARRAY_MAX_SIZE_ELEMENT ou le nombre d'element
 *             est superieur a CWB_ARRAY_MAX_NB_ELEMENT.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayCreateDebug(char *module,char *file,int line,
							   CWB_ArrayId        *anId,
							   Int32               anEltSize,
							   Int32               aNbElts
							   );
CWB_Error CWB_arrayCreate(
						  CWB_ArrayId        *anId,
						  Int32               anEltSize,
						  Int32               aNbElts
						  );


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayInitialize()
 */
/*!
 *    Cette fonction permet d'initialiser un tableau dynamique.
 *    A noter que CWB_arrayCreate fait appel a cette fonction.
 *
 * \brief    initialise un tableau dynamique 
 *
 * \param    anId 
 *             Le dynamic array a initialiser.
 * \param    anEltSize 
 *             Taille d'un element
 *             (0 < anEltSize <= CWB_ARRAY_MAX_SIZE_ELEMENT).
 * \param    aNbElts 
 *             Nombre d'element prevu initialement
 *             (0 < aNbElts <= CWB_ARRAY_MAX_NB_ELEMENT).
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId
 * \li       CWB_BAD_ALLOC 
 *             Allocation impossible.
 * \li       CWB_BAD_VALUE 
 *             La taille des elements est superieur a
 *             CWB_ARRAY_MAX_SIZE_ELEMENT ou le nombre d'element
 *             est superieur a CWB_ARRAY_MAX_NB_ELEMENT.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayInitializeDebug(char *module,char *file,int line,
              CWB_ArrayId        anId,
              Int32              anEltSize,
              Int32              aNbElts
             );

CWB_Error CWB_arrayInitialize(
              CWB_ArrayId        anId,
              Int32              anEltSize,
              Int32              aNbElts
             );

#define CWB_ARRAY_RAZ(anId) \
        { \
           (anId)->flag     = (Bit8)0; \
           (anId)->eltSize  = (Card8)0; \
           (anId)->nbElts   = (Card16)0; \
           (anId)->nbSpaces = (Card16)0; \
           (anId)->tabBloc  = CWB_NULL_ARRAY_BLOC; \
        }
	/**< Macro effectuant une remise a zero complete de l'entete. */

#define CWB_ARRAY_CLEAN(anId) \
        { \
           (anId)->nbElts   = 0; \
           (anId)->nbSpaces = 0; \
           (anId)->tabBloc  = CWB_NULL_ARRAY_BLOC; \
        }
	/**< Macro effectuant une remise a zero du nombre d'element du tableau. */


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayAddElt()
 */
/*!
 *    Cette fonction ajoute un element a la fin du tableau.
 *    Le tableau est realloue a une taille plus grande si necessaire.
 *
 * \brief    ajoute un element au tableau dynamique en derniere position. 
 *
 * \param    anId 
 *             Le dynamic array.
 * \param    anElt 
 *             Element a ajouter
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId
 * \li       CWB_BAD_VALUE 
 *             L'element est incorrecte.
 * \li       CWB_BAD_ALLOC 
 *             Allocation impossible.
 * \li       CWB_BAD_FREE 
 *             Liberation impossible.
 * \li       CWB_BAD_USE 
 *             Le tableau est plein et ne peut pas etre agrandi
 *             dynamiquement.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayAddEltDebug(char *module,char *file,int line,
              CWB_ArrayId         anId,
              Void               *anElt
             );

CWB_Error CWB_arrayAddElt(
              CWB_ArrayId         anId,
              Void               *anElt
             );

/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arraySearchElt()
 */
/*!
 *    Cette fonction permet de rechercher un element dans un tableau. Lorsque
 *    l'element appartient effectivement au tableau l'argument "anIndice" est
 *    initialise avec l'indice de l'element dans le tableau sinon l'argument
 *    "anIndice" contient la valeur "CWB_ARRAY_NO_ELEMENT".
 *
 * \brief    recherche un element au tableau dynamique 
 *
 * \param    anId 
 *             Identificateur du tableau dynamique.
 * \param    anElt 
 *             Element a ajouter
 * \param    anIndice 
 *             Indice de l'element dans le tableau (valeur initialisee en retour de
 *             fonction). Lorsque l'element n'est pas dans le tableau la valeur de
 *             l'indice retournee est "CWB_ARRAY_NO_ELEMENT".
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId
 * \li       CWB_BAD_VALUE 
 *             L'element est incorrecte.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arraySearchElt(
              CWB_ArrayId         anId,
              Void               *anElt,
              Int32              *anIndice
             );

#define CWB_ARRAY_NO_ELEMENT -1
	/**< Macro definissant la valeur retournee pour l'indice lorsque l'element
   n'appartient pas au tableau. */


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayAddDissimilarElt()
 */
/*!
 *    Cette fonction permet d'ajouter un element dans un tableau sans doublon.
 *    Lorsque l'element existe deja, l'element n'est pas ajoute, et l'indice de
 *    l'element existant est retourne. Lorsque l'element n'existe pas, il est
 *    ajoute en bout de tableau, et son indice est retourne.
 *
 * \brief    ajoute un element au tableau dynamique sans doublon. 
 *
 * \param    anId 
 *             Identificateur du tableau dynamique.
 * \param    anElt 
 *             Element a ajouter
 * \param    anIndice 
 *             Indice de l'element dans le tableau (valeur initialisee en retour de
 *             fonction).
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId
 * \li       CWB_BAD_VALUE 
 *             L'element est incorrecte.
 * \li       CWB_BAD_ALLOC 
 *             Allocation impossible.
 * \li       CWB_BAD_FREE 
 *             Liberation impossible.
 * \li       CWB_BAD_USE 
 *             Le tableau est plein et ne peut pas etre agrandi
 *             dynamiquement.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayAddDissimilarEltDebug(char *module,char *file,int line,
              CWB_ArrayId         anId,
              Void               *anElt,
              Int32              *anIndice
             );

CWB_Error CWB_arrayAddDissimilarElt(
              CWB_ArrayId         anId,
              Void               *anElt,
              Int32              *anIndice
             );

/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayInsertElt()
 */
/*!
 *    Cette fonction insere un element a une position donnee du tableau.
 *    Le tableau est realloue a une taille plus grande si necessaire.
 *    Lorsque la position d'insersion est negative l'element est place en
 *    premier position, et lorsque la position indiquee est superieur au
 *    dernier element du tableau, l'element est ajoute en derniere position.
 *
 * \brief    insere un element dans le tableau dynamique 
 *
 * \param    anId 
 *             Le dynamic array.
 * \param    aPos 
 *             Position d'insertion.
 * \param    anElt 
 *             Element a inserer.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId
 * \li       CWB_BAD_VALUE 
 *             L'element est incorrecte.
 * \li       CWB_BAD_ALLOC 
 *             Allocation impossible.
 * \li       CWB_BAD_FREE 
 *             Liberation impossible.
 * \li       CWB_BAD_USE 
 *             Le tableau est plein et ne peut pas etre agrandi
 *             dynamiquement.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayInsertEltDebug(char *module,char *file,int line,
              CWB_ArrayId         anId,
              Int32               aPos,
              Void               *anElt
             );

CWB_Error CWB_arrayInsertElt(
              CWB_ArrayId         anId,
              Int32               aPos,
              Void               *anElt
             );


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayReplaceElt()
 */
/*!
 *    Cette fonction remplace un element a une position donnee du tableau.
 *
 * \brief    remplace un element dans le tableau dynamique 
 *
 * \param    anId 
 *             Le dynamic array.
 * \param    aPos 
 *             Position de remplacement.
 * \param    anElt 
 *             Element a mettre a la place.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId.
 * \li       CWB_BAD_VALUE 
 *             L'element ou la position est incorrecte.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayReplaceElt(
              CWB_ArrayId         anId,
              Int32               aPos,
              Void               *anElt
             );


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayRemoveElt()
 */
/*!
 *    Cette fonction retire un element d'une position donnee du tableau et retasse
 *    tous les autres en conservant l'ordre, afin de supprimer le trou genere.
 *
 * \brief    retire un element du tableau dynamique 
 *
 * \param    anId 
 *             Le dynamic array.
 * \param    aPos 
 *             Position de l'element a retirer.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId.
 * \li       CWB_BAD_VALUE 
 *             Mauvaise position de retrait.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayRemoveElt(
              CWB_ArrayId        anId,
              Int32              aPos
             );


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayGetElt()
 */
/*!
 *    Cette fonction retourne un pointeur sur l'element se trouvant a une position
 *    donnee du tableau.
 *
 * \brief    accede a un element du tableau dynamique par pointeur 
 *
 * \param    anId 
 *             Le dynamic array.
 * \param    aPos 
 *             Position de l'element a acceder.
 * \param    anElt 
 *             Element retourne.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId.
 * \li       CWB_BAD_VALUE 
 *             Mauvaise position d'acces.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayGetElt(
              CWB_ArrayId          anId,
              Int32                aPos,
              Void               **anElt
             );


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayCopyElt()
 */
/*!
 *    Cette fonction copie l'element se trouvant a une position donnee du tableau
 *    dans un element passe en argument.
 *    
 *
 * \brief    recopie un element du tableau dynamique 
 *
 * \param    anId 
 *             Le dynamic array.
 * \param    aPos 
 *             Position de l'element a copier.
 * \param    anElt 
 *             Element dans lequel retourner la copie.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId.
 * \li       CWB_BAD_VALUE 
 *             Mauvaise position d'acces.
 * 
 */
/******************************************************************************\
\******************************************************************************/
 
CWB_Error CWB_arrayCopyElt(
              CWB_ArrayId          anId,
              Int32                aPos,
              Void                *anElt
             );


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayGetLength()
 */
/*!
 *    Cette fonction retourne le nombre d'element du tableau.
 *
 * \brief    accede au nombre d'element d'un tableau dynamique 
 *
 * \param    anId 
 *             Le dynamic array.
 * \param    anEltCount 
 *             Nombre d'element retourne.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayGetLength(
              CWB_ArrayId         anId,
              Int32              *anEltCount
             );

#define CWB_ARRAY_LENGTH(anId) ((anId)->nbElts)
	/**< Macro permettant d'acceder directement a la taille du tableau. */


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayFlush()
 */
/*!
 *    Cette fonction vide le tableau.
 *
 * \brief    vide le tableau dynamique de tous ces elements 
 *
 * \param    anId 
 *             Le dynamic array.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayFlush(
              CWB_ArrayId        anId
              );


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayDelete()
 */
/*!
 *    Cette fonction detruit le tableau. Lorsque l'entete du tableau n'a pas ete
 *    allouee, la fonction ne detruit que les donnees du tableau, par contre,
 *    lorsque l'entete a ete allouee, la fonction detruit l'entete et les donnees.
 *    Lorsque le tableau est non destructible (champ flag positionne a la valeur
 *    " CWB_ARRAY_NO_FREE_MASK ") la fonction ne fait rien.
 *
 * \brief    detruit le tableau dynamique 
 *
 * \param    anId 
 *             Le dynamic array.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId.
 * \li       CWB_BAD_FREE 
 *             Liberation impossible.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayDeleteDebug(char *module,char *file,int line,
              CWB_ArrayId         anId
             );

CWB_Error CWB_arrayDelete(
              CWB_ArrayId        anId
             );


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayIsEmpty()
 */
/*!
 *    Cette fonction teste si le tableau est vide.
 *
 * \brief    teste si le tableau dynamique est vide 
 *
 * \param    anId 
 *             Le dynamic array.
 * \param    aBoolean 
 *             Boolean indiquant si le tableau est vide ou non:
 *             - si aBoolean = True , il est vide;
 *             - si aBoolean = False, il n'est pas vide.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayIsEmpty(
              CWB_ArrayId         anId,
              CWB_Status         *aBoolean
             );

#define CWB_ARRAY_ISEMPTY(anId) ((anId)->nbElts == 0)
	/**< Macro permettant permettant de savoir si le tableau est vide sans avoir
   d'appel fonctionel. */


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayIsFull()
 */
/*!
 *    Cette fonction teste si le tableau est plein.
 *
 * \brief    teste si le tableau dynamique est plein 
 *
 * \param    anId 
 *             Le dynamic array.
 * \param    aBoolean 
 *             Boolean indiquant si le tableau est plein ou non:
 *             - si aBoolean = True , il est plein;
 *             - si aBoolean = False, il n'est pas plein.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Mauvais argument anId.
 * 
 */
/******************************************************************************\
\******************************************************************************/

CWB_Error CWB_arrayIsFull(
              CWB_ArrayId         anId,
              CWB_Status         *aBoolean
             );

#define CWB_ARRAY_ISFULL(anId) \
        (((anId)->nbSpaces == (anId)->nbElts) ? TRUE : FALSE)


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arraySizeOf()
 */
/*!
 *    Cette fonction permet de recuperer la taille memoire allouee pour un tableau
 *    dynamique.
 *    
 *
 * \brief    retourne la taille allouee d'un tableau dynamique 
 *
 * \param    anId 
 *             Identificateur du tableau dynamique.
 * 
 * \return
 * \li       Taille 
 *             memoire allouee pour le tableau dynamique en octets ou 0 en cas
 * \li       d'echec 
 *             de la fonction.
 * 
 */
/******************************************************************************\
\******************************************************************************/
 
Int32 CWB_arraySizeOf(
              CWB_ArrayId           anId
             );


/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_printArray()
 */
/*!
 *    Cette fonction imprime le contenu d'un tableau dynamique. Cette fonction
 *    n'est developpee que pour les besoins de debuggage.
 *    
 *
 * \brief    imprime le contenue d'un tableau dynamique 
 *
 * \param    anId 
 *             Identificateur du tableau dynamique.
 * 
 * \return
 * \li       CWB_SUCCESS 
 *             Succes de l'execution.
 * \li       CWB_BAD_OBJECT 
 *             Le tableau dynamique n'est pas valide (pointeur nul).
 * 
 */
/******************************************************************************\
\******************************************************************************/
 
CWB_Error CWB_printArray(
              CWB_ArrayId           anId
             );



#if 0

#ifndef RELEASE
#define CWB_arrayCreate(ID,SIZE,NB) \
CWB_arrayCreateDebug(__DBGMODULENAME__, __DBGFILENAME__, __LINE__,ID,SIZE,NB)
#define CWB_arrayInitialize(ID,SIZE,NB) \
CWB_arrayInitializeDebug(__DBGMODULENAME__, __DBGFILENAME__, __LINE__,ID,SIZE,NB)
#define CWB_arrayAddElt(ID,ELT) \
CWB_arrayAddEltDebug(__DBGMODULENAME__, __DBGFILENAME__, __LINE__,ID,ELT)
#define CWB_arrayAddDissimilarElt(ID,ELT,IND) \
CWB_arrayAddDissimilarEltDebug(__DBGMODULENAME__, __DBGFILENAME__, __LINE__,ID,ELT,IND)
#define CWB_arrayInsertElt(ID,POS,EL) \
CWB_arrayInsertEltDebug(__DBGMODULENAME__, __DBGFILENAME__, __LINE__,ID,POS,EL)
#define CWB_arraydelete(ID) \
CWB_arrayDeleteDebug(__DBGMODULENAME__, __DBGFILENAME__, __LINE__,ID)
#endif

#endif

#endif

#endif /*_CWB_ARRAY_H_*/
/*! @} */

