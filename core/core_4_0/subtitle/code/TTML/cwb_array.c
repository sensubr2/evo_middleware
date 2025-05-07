/******************************************************************************\
\******************************************************************************/
/*!
 * \file     CWB_array.c
 *
 *           Fonctions du type "Tableau dynamique"
 *
 * \brief    Fonctions du type "Tableau dynamique"
 *
 */
/*!
 * \addtogroup CWB (Common Web Browser)
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/

#include "fusion2core.h"
#include "cwb_array_inc.h"
#include "cwb_friend.h"
#include "cwb_alloc.h"


#define ALLOC(x) MEMMAN_API_AllocStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (x) )
#define FREE(p)  MEMMAN_API_FreeStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (p) )

#define ARRAY_INIT(ID,SIZE,NB) CWB_arrayInitialize(ID,SIZE,NB)
#define ARRAY_RESIZE(ID) CWB_arrayResize(ID)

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
 *    Attention: Cette fonction ne peut etre appele que si le premier bloc est
 *    deja alloue.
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

#if 1

CWB_Error CWB_arrayResizeDebug(char *module,char *file,int line,
                   CWB_ArrayId anId) 
{ 
   (void)(module);
   (void)(file);
   (void)(line);
   return CWB_arrayResize(anId); 
}

CWB_Error CWB_arrayResize(CWB_ArrayId anId)

#else

#undef CWB_arrayResize

CWB_Error CWB_arrayResize(CWB_ArrayId anId) 
{ 
  return CWB_arrayResizeDebug(__DBGMODULENAME__, __DBGFILENAME__,
                  __LINE__,anId); 
}

CWB_Error CWB_arrayResizeDebug(char *module,char *file,int line,CWB_ArrayId anId)

#endif
{

   CWB_Error      error     = CWB_SUCCESS;
   Int16          maxSpaces = 0;
   Int16          maxSize   = 0;
   Int16          newSpaces = 0;
   Int16          newSize   = 0;
   CWB_ArrayBloc *newBloc   = CWB_NULL_ARRAY_BLOC;
   CWB_ArrayBloc *bloc      = CWB_NULL_ARRAY_BLOC;

   /* Test du redimentionnement dynamique du tableau. */
   if(((uint32_t)anId->flag & (uint32_t)CWB_ARRAY_DYNAMIC_MASK) == (uint32_t)0)
   {
      return CWB_BAD_USE;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* >>>>>>>>>> ATTENTION, dans cette fonction, il n'y a pas de controle sur
      le fait que le nombre total d'element ne depasse pas la valeur
      CWB_ARRAY_MAX_NB_ELEMENT. <<<<<<<<<< */

   /* Calcul du nombre maximum d'element pouvant contenir dans un bloc. */
   maxSpaces = ((Int16)CWB_ARRAY_BLOC_SIZE_MAX - (Int16)SIZE_HEADER_BLOC) / ((Int16)anId->eltSize);

   /* Calcul de la taille maximum d'un bloc. */
   maxSize = (maxSpaces * (Int16)anId->eltSize) + (Int16)SIZE_HEADER_BLOC;

   /* Lorsque le tableau ne contient qu'un seul bloc et que le premier bloc n'a
      pas atteind sa taille maximum. */
   if((anId->tabBloc->next == NULL) && ((Int16) anId->nbSpaces < maxSpaces)) {

      /* Le premier bloc doit etre etendu jusqu'a concurence de la taille
         maximum d'un bloc. */

      /* Calcul de la nouvelle taille du premier bloc. */
      newSpaces = (Int16)anId->nbSpaces * (Int16)2;

      /* Control que le nombre d'espaces alloues ne depasse pas le capacite
         maximum d'un bloc. */
      if(newSpaces > maxSpaces) {
         newSpaces = maxSpaces;
      }

      /* Calcul de la nouvelle taille du bloc. */
      newSize = ((Int16)anId->eltSize * (Int16)newSpaces) + (Int16)SIZE_HEADER_BLOC;

      /* Allocation d'un nouveau bloc. */
      newBloc = (CWB_ArrayBloc *) ALLOC((uint32_t)newSize);
      if(newBloc == CWB_NULL_ARRAY_BLOC) {
         error = CWB_BAD_ALLOC;
      }
      else {

     /* Transfert des donnees dans le nouveau bloc. */
     newBloc->nbElts   = anId->nbElts;
     newBloc->nbSpaces = (Card16) newSpaces;
     newBloc->next     = CWB_NULL_ARRAY_BLOC;

     memcpy((Void *) &(newBloc->tabElt),
        (Void *) &(anId->tabBloc->tabElt),
        ((size_t)anId->nbElts * (size_t)anId->eltSize));

     /* Liberation de l'ancien bloc. */
     (void)FREE((String) anId->tabBloc);

     /* Affectation du nouveau bloc au tableau dynamique. */
     anId->tabBloc = newBloc;

     /* Affectation de la nouvelle taille au tableau. */
     anId->nbSpaces = (Card16)newSpaces;

      }
   }

   /* Allocation d'un nouveau bloc de taille maximum. */
   else {

      /* Allocation du nouveau bloc. */
      newBloc = (CWB_ArrayBloc *) ALLOC((uint32_t)maxSize);
      if(newBloc == CWB_NULL_ARRAY_BLOC) {
         error = CWB_BAD_ALLOC;
      }
      else {

     /* Initialisation du nouveau bloc. */
     newBloc->nbElts   = (Card16)0;
     newBloc->nbSpaces = (Card16) maxSpaces;
     newBloc->next     = CWB_NULL_ARRAY_BLOC;

     /* Chainage du nouveau bloc. */
     bloc = anId->tabBloc;
     while(bloc->next != CWB_NULL_ARRAY_BLOC) {
        bloc = bloc->next;
     }
     bloc->next = newBloc;

     /* Affectation de la nouvelle taille au tableau. */
     anId->nbSpaces += (Card16)maxSpaces;

      }
   }

   /* Sortie de la fonction. */
   return(error);
}

/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayCreate()
 */
/*!
 *    Cette fonction permet de creer un tableau dynamique.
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

#if 1

CWB_Error CWB_arrayCreateDebug(char *module,char *file,int line,
                   CWB_ArrayId *anId,Int32 anEltSize,Int32 aNbElts) 
{ 
   (void)(module);
   (void)(file);
   (void)(line);
   return CWB_arrayCreate(anId,anEltSize,aNbElts); 
}

CWB_Error CWB_arrayCreate(
              CWB_ArrayId        *anId, 
              Int32               anEltSize,
              Int32               aNbElts
             )

#else

#undef CWB_arrayCreate

CWB_Error CWB_arrayCreate(CWB_ArrayId *anId,Int32 anEltSize,Int32 aNbElts) 
{ 
   return CWB_arrayCreateDebug(__DBGMODULENAME__, __DBGFILENAME__,
                               __LINE__,anId,anEltSize,aNbElts); 
}

CWB_Error CWB_arrayCreateDebug(char *module,char *file,int line,
                               CWB_ArrayId        *anId,
                               Int32               anEltSize,
                               Int32               aNbElts
                               )

#endif
{
   CWB_Error          error = CWB_SUCCESS;
   CWB_ArrayId        id;
   

   /* Allocation de l'entete du tableau dynamique. */
   id = (CWB_ArrayId) ALLOC(sizeof(CWB_ArrayHeader));
   if(id == CWB_NULL_ARRAY_ID) {
      *anId = CWB_NULL_ARRAY_ID;
      error = CWB_BAD_ALLOC;
   }
   else {

      /* Initialisation diverse. */
      error     = ARRAY_INIT(id, anEltSize, aNbElts);
      /*id->flag |= CWB_ARRAY_ALLOC_HEADER_MASK;*/id->flag = (Bit8)id->flag | (Bit8)CWB_ARRAY_ALLOC_HEADER_MASK;
      *anId     = id;
   }

   /* Sortie de la fonction. */
   return error;
}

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

#if 1

CWB_Error CWB_arrayInitializeDebug(char *module,char *file,int line,
                                                                   CWB_ArrayId anId,Int32 anEltSize,Int32 aNbElts)
{
   (void)(module);
   (void)(file);
   (void)(line);
   return CWB_arrayInitialize(anId,anEltSize,aNbElts); 
}

CWB_Error CWB_arrayInitialize(
              CWB_ArrayId        anId, 
              Int32              anEltSize,
              Int32              aNbElts
             )

#else

#undef CWB_arrayInitialize

CWB_Error CWB_arrayInitialize(CWB_ArrayId anId,Int32 anEltSize,Int32 aNbElts)
{
   return CWB_arrayInitializeDebug(__DBGMODULENAME__, __DBGFILENAME__,
                                   __LINE__,anId,anEltSize,aNbElts); 
}

CWB_Error CWB_arrayInitializeDebug(char *module,char *file,int line,
              CWB_ArrayId        anId,
              Int32              anEltSize,
              Int32              aNbElts
             )

#endif
{
   CWB_Error      error = CWB_SUCCESS;
   Int16          size  = 0;
   CWB_ArrayBloc *bloc  = CWB_NULL_ARRAY_BLOC;

   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID)
   {
      return CWB_BAD_OBJECT;
   }

   /* Test la qualite de la taille des elements. */
   if((anEltSize > CWB_ARRAY_MAX_SIZE_ELEMENT) || (anEltSize <= 0))
   {
      return CWB_BAD_VALUE;
   }

   /* Test la qualite du nombre d'elements. */
   if((aNbElts > CWB_ARRAY_MAX_NB_ELEMENT) || (aNbElts <= 0))
   {
      return CWB_BAD_VALUE;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* >>>>>>>>>> Attention le nombre d'element souhaite peut depasser la
      taille maximum d'un bloc, il faut donc allouer plusieurs blocs.
      <<<<<<<<<< */

   /* Calcul de la nouvelle taille du bloc. */
   size = ((Int16)anEltSize * (Int16)aNbElts) + (Int16)SIZE_HEADER_BLOC;

   /* Allocation du premier bloc. */
   bloc = (CWB_ArrayBloc *) ALLOC((uint32_t)size);
   if(bloc == CWB_NULL_ARRAY_BLOC) {
      anId->flag     = (Bit8)CWB_ARRAY_DYNAMIC_MASK;
      anId->eltSize  = (Card8)0;
      anId->nbElts   = (Card16)0;
      anId->nbSpaces = (Card16)0;
      anId->tabBloc  = CWB_NULL_ARRAY_BLOC;
      error          = CWB_BAD_ALLOC;
   }
   else {

      /* Initialisation du bloc. */
      bloc->nbElts   = (Card16)0;
      bloc->nbSpaces = (Card16) aNbElts;
      bloc->next     = CWB_NULL_ARRAY_BLOC;

      /* Initialisation de l'entete du tableau. */
      anId->flag     = (Bit8)CWB_ARRAY_DYNAMIC_MASK;
      anId->nbElts   = (Card16)0;
      anId->eltSize  = (Card16) anEltSize;
      anId->nbSpaces = (Card16) aNbElts;
      anId->tabBloc  = bloc;

   }

   /* Sortie de la fonction. */
   return error;
}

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

#if 1

CWB_Error CWB_arrayAddEltDebug(char *module,char *file,int line,
                               CWB_ArrayId anId,Void *anElt)
{
   (void)(module);
   (void)(file);
   (void)(line);
   return CWB_arrayAddElt(anId,anElt);
}

CWB_Error CWB_arrayAddElt(
              CWB_ArrayId         anId, 
              Void               *anElt
             )

#else

#undef CWB_arrayAddElt

CWB_Error CWB_arrayAddElt(CWB_ArrayId anId,Void *anElt)
{
   return CWB_arrayAddEltDebug(__DBGMODULENAME__, __DBGFILENAME__,
                               __LINE__,anId,anElt);
}

CWB_Error CWB_arrayAddEltDebug(char *module,char *file,int line,
              CWB_ArrayId         anId,
              Void               *anElt
             )

#endif
{
   CWB_Error      error = CWB_SUCCESS;
   CWB_ArrayBloc *bloc;
   Char          *elts;

   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }

   /* Test la qualite de l'element. */
   if(anElt == NULL) {
      return CWB_BAD_VALUE;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* Lorsqu'il n'y a plus de place de libre dans le tableau, celui-ci est
      agrandi. */
   if(anId->nbElts >= anId->nbSpaces) {
      error = ARRAY_RESIZE(anId);
   }

   if(error == CWB_SUCCESS) {

      /* Recherche du premier bloc qui contient une place libre. */
      bloc = anId->tabBloc;
      while(   (bloc->next != CWB_NULL_ARRAY_BLOC)
            && (bloc->nbElts >= bloc->nbSpaces)) {
         bloc = bloc->next;
      }

      /* Ajout de l'element dans le tableau. */
      elts = ((Char *) &(bloc->tabElt)) + (bloc->nbElts * anId->eltSize);
      memcpy(elts, anElt, (size_t)anId->eltSize);
      anId->nbElts += (Card16)1;
      bloc->nbElts += (Card16)1;

   }

   /* Sortie de la fonction. */
   return error;
}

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
             )
{
   CWB_Error      error  = CWB_SUCCESS;
   CWB_ArrayBloc *bloc;
   Int32          indice = -1;
   Int            pas;
   Int            boucle;
   Int32         *ref4;
   Int32         *val4;
   Int16         *val2;
   Int16         *ref2;
   Int8          *val1;
   Int8          *ref1;
   Boolean        find   = (Boolean)FALSE;
   Card16         numElt;
   Int            i;


   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      *anIndice = CWB_ARRAY_NO_ELEMENT;
      return CWB_BAD_OBJECT;
   }

   /* Test la qualite de l'element. */
   if(anElt == NULL) {
      *anIndice = CWB_ARRAY_NO_ELEMENT;
      return CWB_BAD_VALUE;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /*
    * Recherche de l'element dans le tableau.
    */

   /* Calcul du mode de comparaison optimise et du nombre d'iteration. */
   pas = ((Int)anId->eltSize) % (Int)4;
   if(pas == 0) {
      pas = 4;
   }
   else if(pas == 3) {
      pas = 1;
   }else{/*Pour faire plaisir à MISRA*/}
   boucle = (Int)anId->eltSize /pas;

   /* Optimisation de la comparaison en fonction de la taille des elements. */
   switch(pas) {

      /* Comparaison 4 octets par 4 octets. */
    case 4:

      /* Parcour des blocs du tableau. */
      bloc = anId->tabBloc;
      while((bloc != CWB_NULL_ARRAY_BLOC) && (find == (Boolean)FALSE)) {

         /* Parcour des elements du bloc. */
         for(numElt = (Card16)0;
             (numElt < bloc->nbElts) && (find == (Boolean)FALSE);
             numElt++) {

            /* Les elements sont comptabilises au fur et a mesure. */
            indice ++;

            /* Boucle sur les octets de l'element. */
            find = (Boolean)TRUE;
            val4 = ((Int32 *) (&(bloc->tabElt))) + ((Int32)boucle * (Int32)numElt);
            ref4 = (Int32 *) anElt;
            find = (Boolean)TRUE;
            for(i = 0; i < boucle; i++) {
               if(*val4 != *ref4) {
                  find = (Boolean)FALSE;
                  break;
               }
               val4++;
               ref4++;
            }
         }

         /* Passage au bloc suivant. */
         bloc = bloc->next;

      }
      break;

      /* Comparaison 2 octets par 2 octets. */
    case 2:

      /* Parcour des blocs du tableau. */
      bloc = anId->tabBloc;
      while((bloc != CWB_NULL_ARRAY_BLOC) && (find == (Boolean)FALSE)) {

         /* Parcour des elements du bloc. */
         for(numElt = (Card16)0;
             (numElt < bloc->nbElts) && (find == (Boolean)FALSE);
             numElt++) {

            /* Les elements sont comptabilises au fur et a mesure. */
            indice ++;

            /* Boucle sur les octets de l'element. */
            find = (Boolean)TRUE;
            val2 = ((Int16 *) (&(bloc->tabElt))) + ((Int16)boucle * (Int16)numElt);
            ref2 = (Int16 *) anElt;
            find = (Boolean)TRUE;
            for(i = 0; i < boucle; i++) {
               if(*val2 != *ref2) {
                  find = (Boolean)FALSE;
                  break;
               }
               val2++;
               ref2++;
            }
         }

         /* Passage au bloc suivant. */
         bloc = bloc->next;

      }
      break;

      /* Comparaison octet par octet. */
    default:

      /* Parcour des blocs du tableau. */
      bloc = anId->tabBloc;
      while((bloc != CWB_NULL_ARRAY_BLOC) && (find == (Boolean)FALSE)) {

         /* Parcour des elements du bloc. */
         for(numElt = (Card16)0;
             (numElt < bloc->nbElts) && (find == (Boolean)FALSE);
             numElt++) {

            /* Les elements sont comptabilises au fur et a mesure. */
            indice ++;

            /* Boucle sur les octets de l'element. */
            find = (Boolean)TRUE;
            val1 = ((Int8 *) (&(bloc->tabElt))) + ((Int8)boucle * (Int8)numElt);
            ref1 = (Int8 *) anElt;
            find = (Boolean)TRUE;
            for(i = 0; i < boucle; i++) {
               if(*val1 != *ref1) {
                  find = (Boolean)FALSE;
                  break;
               }
               val1++;
               ref1++;
            }
         }

         /* Passage au bloc suivant. */
         bloc = bloc->next;

      }
      break;

   }

   /* Initialisation de la valeur en retour. */
   if(find == (Boolean)FALSE) {
      *anIndice = CWB_ARRAY_NO_ELEMENT;
   }
   else {
      *anIndice = indice;
   }

   /* Sortie de la fonction. */
   return error;
}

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

#if 1

CWB_Error CWB_arrayAddDissimilarEltDebug(char *module,char *file,int line,
                                         CWB_ArrayId anId,Void *anElt,Int32 *anIndice)
{
   (void)(module);
   (void)(file);
   (void)(line);
   return CWB_arrayAddDissimilarElt(anId,anElt,anIndice);
}

CWB_Error CWB_arrayAddDissimilarElt(
              CWB_ArrayId         anId,
              Void               *anElt,
              Int32              *anIndice
             )

#else

#undef CWB_arrayAddDissimilarElt

CWB_Error CWB_arrayAddDissimilarElt(CWB_ArrayId anId,Void *anElt,Int32 *anIndice)
{
   return CWB_arrayAddDissimilarEltDebug(__DBGMODULENAME__, __DBGFILENAME__,
                                         __LINE__,anId,anElt,anIndice);
}

CWB_Error CWB_arrayAddDissimilarEltDebug(char *module,char *file,int line,
              CWB_ArrayId         anId,
              Void               *anElt,
              Int32              *anIndice
             )

#endif
{
   CWB_Error      error  = CWB_SUCCESS;
   CWB_ArrayBloc *bloc;
   Char          *elts;


   /* Recherche de l'element dans le tableau.  */
   error = CWB_arraySearchElt(anId, anElt, anIndice);

   /* Lorsque l'element n'a pas ete trouve, il est ajoute en fin de tableau. */
   if((error == CWB_SUCCESS) && ((*anIndice) == CWB_ARRAY_NO_ELEMENT)) {

      /* Lorsqu'il n'y a plus de place de libre dans le tableau, celui-ci est
         agrandi. */
      if(anId->nbElts >= anId->nbSpaces) {
         error = ARRAY_RESIZE(anId);
      }

      if(error == CWB_SUCCESS) {

         /* Recherche du premier bloc qui contient une place libre. */
         bloc = anId->tabBloc;
         while(   (bloc->next != CWB_NULL_ARRAY_BLOC)
               && (bloc->nbElts >= bloc->nbSpaces)) {
            bloc = bloc->next;
         }

         /* Copie de l'element dans le tableau. */
         elts = ((Char *) &(bloc->tabElt)) + (bloc->nbElts * anId->eltSize);
         memcpy(elts, anElt, (size_t)anId->eltSize);

         /* Initialisation de la valeur en retour. */
         *anIndice = (Int32)anId->nbElts;

         /* Incrementation du nombre d'element dans le tableau. */
         anId->nbElts += (Card16)1;
         bloc->nbElts += (Card16)1;

      }

      /* En cas d'echec de l'agrandissement du tableau. */
      else {
         *anIndice = CWB_ARRAY_NO_ELEMENT;
      }

   }

   /* Sortie de la fonction. */
   return error;
}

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
 *             Position d'insertion. Les positions commencent a 0.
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

#if 1

CWB_Error CWB_arrayInsertEltDebug(char *module,char *file,int line,
                                  CWB_ArrayId anId,Int32 aPos,Void *anElt)
{
   (void)(module);
   (void)(file);
   (void)(line);
   return CWB_arrayInsertElt(anId,aPos,anElt);
}

CWB_Error CWB_arrayInsertElt(
              CWB_ArrayId         anId,
              Int32               aPos,
              Void               *anElt
             )

#else

#undef CWB_arrayInsertElt

CWB_Error CWB_arrayInsertElt(CWB_ArrayId anId,Int32 aPos,Void *anElt)
{
   return CWB_arrayInsertEltDebug(__DBGMODULENAME__, __DBGFILENAME__,
                                  __LINE__,anId,aPos,anElt);
}

CWB_Error CWB_arrayInsertEltDebug(char *module,char *file,int line,
              CWB_ArrayId         anId,
              Int32               aPos,
              Void               *anElt
             )

#endif
{
   CWB_Error      error     = CWB_SUCCESS;
   Card16         position;
   Card16         offsetPos = (Card16)0;
   CWB_ArrayBloc *bloc      = CWB_NULL_ARRAY_BLOC;
   CWB_ArrayBloc *blocTmp   = CWB_NULL_ARRAY_BLOC;
   CWB_ArrayBloc *blocNext  = CWB_NULL_ARRAY_BLOC;
   CWB_ArrayBloc *blocSave  = CWB_NULL_ARRAY_BLOC;
   Void          *eltOrig;
   Void          *eltDest;
   Int            i;
   Card16         eltSize;


   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }

   /* Test la qualite de l'element. */
   if(anElt == NULL) {
      return CWB_BAD_VALUE;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* Controle de la qualite de la position. */
   if(aPos < 0) {
      position = (Card16)0;
   }
   else if(aPos > (Int32) anId->nbElts) {
      position = anId->nbElts;
   }
   else {
      position = (Card16) aPos;
   }

   /* Lorsqu'il n'y a plus de place de libre dans le tableau, celui-ci est
      agrandi. */
   if(anId->nbElts >= anId->nbSpaces) {
      error = ARRAY_RESIZE(anId);
   }

   if(error == CWB_SUCCESS) {

      /* Recherche du bloc contenant la position. */
      bloc = anId->tabBloc;
      while(   (bloc->next != CWB_NULL_ARRAY_BLOC)
            && (position >= (Card16) (offsetPos + bloc->nbElts))) {
         offsetPos += bloc->nbElts;
         bloc = bloc->next;
      }

      /* Inversion du chainage des blocs. */
      blocTmp  = anId->tabBloc;
      blocNext = CWB_NULL_ARRAY_BLOC;
      while(blocTmp->next != CWB_NULL_ARRAY_BLOC) {
         blocSave = blocTmp->next;
         blocTmp->next = blocNext;
         blocNext = blocTmp;
         blocTmp  = blocSave;
      }
      blocTmp->next = blocNext;
      anId->tabBloc = blocTmp;

      /* Decalage du contenu de tous les blocs situes apres la position
         d'insertion. Comme la liste des blocs a ete inversee, les blocs
         a decaler sont places en tete de liste. */
      eltSize = anId->eltSize;
      blocTmp = anId->tabBloc;
      while(blocTmp != bloc) {

         /* Au sein d'un meme bloc, tous les elements sont decale d'une place.
            Le decalage s'effectue en commencant par la fin. */
         eltDest = (Void *) (  ((Char *) &(blocTmp->tabElt))
                             + (blocTmp->nbElts * eltSize));
         for(i = (Int)blocTmp->nbElts; i > (Int)0; i--) {
            eltOrig = (Void *) (((Char *) eltDest) - eltSize);
            memcpy(eltDest, eltOrig, (size_t)eltSize);
            eltDest = eltOrig;
         }

         /* En premier element de chaque bloc, est recopier le dernier element
            du bloc suivant (precedant en realite, car l'ordre des blocs a ete
            inverse). */
         blocNext = blocTmp->next;
         eltOrig = (Void *) (  ((Char *) &(blocNext->tabElt))
                             + (((char)blocNext->nbElts - (char)1) * (char)eltSize));
         memcpy(eltDest, eltOrig, (size_t)eltSize);
         blocTmp->nbElts  += (Card16)1;
         blocNext->nbElts -= (Card16)1;

         /* Passage au bloc suivant. */
         blocTmp = blocNext;

      }

      /* Decalage des elements contenant la position d'insertion. */
      eltDest = (Void *) (  ((Char *) &(bloc->tabElt))
                          + (bloc->nbElts * eltSize));
      for(i = (Int)bloc->nbElts; i >  ((Int)position - (Int)offsetPos); i--) {
         eltOrig = (Void *) (((Char *) eltDest) - eltSize);
         memcpy(eltDest, eltOrig, (size_t)eltSize);
         eltDest = eltOrig;
      }

      /* Insertion du nouvel element. */
      eltDest = (Void *) (  ((Char *) &(bloc->tabElt))
                          + ((position - offsetPos) * eltSize));
      memcpy(eltDest, anElt, (size_t)eltSize);
      blocTmp->nbElts  += (Card16)1;

      /* Le chainage des blocs est replace dans le bon ordre. */
      blocTmp  = anId->tabBloc;
      blocNext = CWB_NULL_ARRAY_BLOC;
      while(blocTmp->next != CWB_NULL_ARRAY_BLOC) {
         blocSave = blocTmp->next;
         blocTmp->next = blocNext;
         blocNext = blocTmp;
         blocTmp  = blocSave;
      }
      blocTmp->next = blocNext;
      anId->tabBloc = blocTmp;

      /* Le nombre de document total du tableau est incremente. */
      anId->nbElts += (Card16)1;

   }

   /* Sortie de la fonction. */
   return error;
}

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
             )
{
   CWB_Error      error     = CWB_SUCCESS;
   Card16         offsetPos = (Card16)0;
   CWB_ArrayBloc *bloc      = CWB_NULL_ARRAY_BLOC;
   Void          *eltDest   = NULL;


   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }

   /* Test la qualite de l'element. */
   if(anElt == NULL) {
      return CWB_BAD_VALUE;
   }

   /* Controle de la qualite de la position. */
   if((aPos < 0) || (aPos >= (Int32) anId->nbElts)) {
      return CWB_BAD_VALUE;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* Recherche du bloc contenant la position. */
   bloc = anId->tabBloc;
   while(   (bloc->next != CWB_NULL_ARRAY_BLOC)
         && (aPos >=  ((Int32)offsetPos + (Int32)bloc->nbElts))) {
      offsetPos += bloc->nbElts;
      bloc = bloc->next;
   }

   /* Remplacement de l'element. */
   eltDest = (Void *) (  ((Char *) &(bloc->tabElt))
                       + (((Char)aPos - (Char)offsetPos) * (Char)anId->eltSize));
   memcpy(eltDest, anElt, (size_t)anId->eltSize);

   /* Sortie de la fonction. */
   return error;
}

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
             )
{
   CWB_Error      error     = CWB_SUCCESS;
   Card16         offsetPos = (Card16)0;
   CWB_ArrayBloc *bloc      = CWB_NULL_ARRAY_BLOC;
   CWB_ArrayBloc *blocTmp   = CWB_NULL_ARRAY_BLOC;
   Void          *eltOrig;
   Void          *eltDest;
   Int            i;
   Card16         eltSize;

   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }

   /* Controle de la qualite de la position. */
   if((aPos < 0) || (aPos >= (Int32) anId->nbElts)) {
      return CWB_BAD_VALUE;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* Recherche du bloc contenant la position. */
   bloc = anId->tabBloc;
   while(   (bloc->next != CWB_NULL_ARRAY_BLOC)
         && (aPos >=  ((Int32)offsetPos + (Int32)bloc->nbElts))) {
      offsetPos += bloc->nbElts;
      bloc = bloc->next;
   }

   /* Decalage de tous les elements du bloc courant. */
   eltSize = anId->eltSize;
   eltDest = (Void *) (  ((Char *) &(bloc->tabElt))
                       + (((Char)aPos - (Char)offsetPos) * (Char)eltSize));
   bloc->nbElts -= (Card16)1;
   for(i =  ((Int)aPos - (Int)offsetPos); i < (Int) bloc->nbElts; i++) {
      eltOrig = (Void *) (((Char *) eltDest) + eltSize);
      memcpy(eltDest, eltOrig, (size_t)eltSize);
      eltDest = eltOrig;
   }

   /* Passage au bloc suivant. */
   blocTmp = bloc->next;
   while(blocTmp != CWB_NULL_ARRAY_BLOC) {

      /* Lorsque le bloc n'a plus d'elements, la boucle est interompue. */
      if(blocTmp->nbElts == (Card16)0) {
         break;
      }

      /* Le premier element du nouveau bloc courant est recopie dans le dernier
         espace du bloc precedent. */
      eltOrig = (Void *) &(blocTmp->tabElt);
      memcpy(eltDest, eltOrig, (size_t)eltSize);
      bloc->nbElts += (Card16)1;

      /* Decalage de tous les elements du bloc courant. */
      eltDest = eltOrig;
      blocTmp->nbElts -= (Card16)1;
      for(i = 0; i < (Int) blocTmp->nbElts; i++) {
         eltOrig = (Void *) (((Char *) eltDest) + eltSize);
         memcpy(eltDest, eltOrig, (size_t)eltSize);
         eltDest = eltOrig;
      }

      /* Passage au bloc suivant. */
      bloc    = blocTmp;
      blocTmp = bloc->next;

   }

   /* Le nombre d'element du tableau est decremente. */
   anId->nbElts -= (Card16)1;

   /* Test pour savoir si le dernier bloc du tableau doit etre effectivement desalloue. */
   if((anId->flag & CWB_ARRAY_DYNAMIC_MASK) != (Bit8)FALSE) {

     /* Recherche du dernier bloc. */
     bloc = anId->tabBloc;
     blocTmp = bloc;
     while(bloc->next != CWB_NULL_ARRAY_BLOC) {
       blocTmp = bloc;
       bloc = bloc->next;
     }

      /* Mise a jour des donnees de l'entete et liberation du dernier bloc. */
      if((bloc->nbElts == (Card16)0) && (bloc != blocTmp)) {
        anId->nbSpaces -= bloc->nbSpaces;
        blocTmp->next = CWB_NULL_ARRAY_BLOC;

        (void)FREE((String) bloc);
      }
   }

   /* Sortie de la fonction. */
   return error;
}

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
             )
{
   CWB_Error      error     = CWB_SUCCESS;
   Card16         offsetPos = (Card16)0;
   CWB_ArrayBloc *bloc      = CWB_NULL_ARRAY_BLOC;

   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }

   /* Controle de la qualite de la position. */
   if((aPos < 0) || (aPos >= (Int32) anId->nbElts)) {
      return CWB_BAD_VALUE;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* Recherche du bloc contenant la position. */
   bloc = anId->tabBloc;
   while(   (bloc->next != CWB_NULL_ARRAY_BLOC)
         && (aPos >=  ((Int32)offsetPos + (Int32)bloc->nbElts))) {
      offsetPos += bloc->nbElts;
      bloc = bloc->next;
   }

   /* Initialisation de l'element en retour. */
   *anElt = (Void *) (  ((Char *) &(bloc->tabElt))
                      + ((aPos - (Int32)offsetPos) * (Int32)anId->eltSize));

   /* Sortie de la fonction. */
   return error;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  CWB_arrayCopyElt()
 */
/*!
 *    Cette fonction copie l'element se trouvant a une position donnee du tableau
 *    dans un element passe en argument.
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
             )
{
   CWB_Error      error     = CWB_SUCCESS;
   Card16         offsetPos = (Card16)0;
   CWB_ArrayBloc *bloc      = CWB_NULL_ARRAY_BLOC;
   Void          *src       = NULL;


   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }

   /* Controle de la qualite de la position. */
   if((aPos < 0) || (aPos >= (Int32) anId->nbElts)) {
      return CWB_BAD_VALUE;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* Recherche du bloc contenant la position. */
   bloc = anId->tabBloc;
   while(   (bloc->next != CWB_NULL_ARRAY_BLOC)
         && (aPos >=  ((Int32)offsetPos + (Int32)bloc->nbElts))) {
      offsetPos += bloc->nbElts;
      bloc = bloc->next;
   }

   /* Copie de l'element. */
   src = (Void *) (  ((Char *) &(bloc->tabElt))
                   + (((Char)aPos - (Char)offsetPos) * (Char)anId->eltSize));
   memcpy(anElt, src, (size_t)anId->eltSize);

   /* Sortie de la fonction. */
   return error;
}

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
              Int32              *aCount)
{
   CWB_Error error = CWB_SUCCESS;

   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID)
   {
      return CWB_BAD_OBJECT;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* Initialisation de la valeur en sortie. */
   *aCount = (Int32)anId->nbElts;

   /* Sortie de la fonction. */
   return error;
}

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

CWB_Error CWB_arrayFlush(CWB_ArrayId        anId)
{
   CWB_Error      error     = CWB_SUCCESS;
   CWB_ArrayBloc *bloc      = CWB_NULL_ARRAY_BLOC;
   CWB_ArrayBloc *blocTmp   = CWB_NULL_ARRAY_BLOC;

   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* Raz du nombre d'elements du tableau. */
   anId->nbElts = (Card16)0;

   /* Raz du nombre d'elements des blocs du tableau. */
   bloc = anId->tabBloc;
   while(bloc != CWB_NULL_ARRAY_BLOC) {
      bloc->nbElts = (Card16)0;
      bloc = bloc->next;
   }

   /* Test pour savoir si les derniers blocs du tableau doivent etre effectivement desalloues. */
   if((anId->flag & CWB_ARRAY_DYNAMIC_MASK) != (Boolean)FALSE) {

      /* Mise a jour des donnees de l'entete. */
      bloc = anId->tabBloc;
      if(bloc != CWB_NULL_ARRAY_BLOC) {
        anId->nbSpaces = bloc->nbSpaces;
        bloc = bloc->next;
        anId->tabBloc->next = CWB_NULL_ARRAY_BLOC;

        /* Desallocation de chaque bloc du tableau sauf du premier. */

        while(bloc != CWB_NULL_ARRAY_BLOC) {
          blocTmp = bloc->next;
          (void)FREE((String) bloc);
          bloc = blocTmp;
        }
      }

   }

   /* Sortie de la fonction. */
   return error;
}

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

#if 1

CWB_Error CWB_arrayDeleteDebug(char *module,char *file,int line,
                               CWB_ArrayId anId) 
{ 
   (void)(module);
   (void)(file);
   (void)(line);
   return CWB_arrayDelete(anId); 
}

CWB_Error CWB_arrayDelete(CWB_ArrayId anId)

#else

#undef CWB_arrayDelete

CWB_Error CWB_arrayDelete(CWB_ArrayId anId) 
{ 
   return CWB_arrayDeleteDebug(__DBGMODULENAME__, __DBGFILENAME__,
                               __LINE__,anId); 
}

CWB_Error CWB_arrayDeleteDebug(char *module,char *file,int line,CWB_ArrayId anId)

#endif
{
   CWB_Error      error     = CWB_SUCCESS;
   CWB_ArrayBloc *bloc      = CWB_NULL_ARRAY_BLOC;
   CWB_ArrayBloc *blocTmp   = CWB_NULL_ARRAY_BLOC;


   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* Test pour savoir si le tableau doit etre effectivement desalloue. */
   if((anId->flag & CWB_ARRAY_NO_FREE_MASK) == (Boolean)FALSE) {

      /* Desallocation de chaque bloc du tableau. */

      bloc = anId->tabBloc;
      while(bloc != CWB_NULL_ARRAY_BLOC) {
         blocTmp = bloc->next;
         (void)FREE((String) bloc);
         bloc = blocTmp;
      }

      /* Raz des donnees de l'entete. */
      anId->eltSize  = (Card8)0;
      anId->nbElts   = (Card16)0;
      anId->nbSpaces = (Card16)0;
      anId->tabBloc  = NULL;

      /* Desallocation de l'entete. */
      if(anId->flag & CWB_ARRAY_ALLOC_HEADER_MASK) {

         (void)FREE((String) anId);
      }

   }

   /* Sortie de la fonction. */

   return error;
}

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
             )
{
   CWB_Error error = CWB_SUCCESS;

   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   if(anId->nbElts == (Card16)0) {
      *aBoolean = (Boolean)TRUE;
   }
   else {
      *aBoolean = (Boolean)FALSE;
   }

   /* Sortie de la fonction. */
   return error;
}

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
             )
{
   CWB_Error error = CWB_SUCCESS;

   /* Test la qualite du tableau dynamique. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   if(anId->nbElts == anId->nbSpaces) {
      *aBoolean = (Boolean)TRUE;
   }
   else {
      *aBoolean = (Boolean)FALSE;
   }

   /* Sortie de la fonction. */
   return error;
}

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
             )
{
   Int32          size = 0;
   CWB_ArrayBloc *bloc = CWB_NULL_ARRAY_BLOC;

   /* Controle de la qualite du tableau. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return 0;
   }

   /* - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

   /* L'entete du tableau est-elle allouee ? */
   if(anId->flag & CWB_ARRAY_ALLOC_HEADER_MASK) {
      size = (Int32) sizeof(CWB_ArrayHeader);
   }

   /* Parcour des blocs alloues. */
   bloc = anId->tabBloc;
   while(bloc != CWB_NULL_ARRAY_BLOC) {

      /* Ajout a la taille globale de la taille du bloc. */
      size +=  ((Int32)bloc->nbSpaces * (Int32)anId->eltSize) + (Int32)SIZE_HEADER_BLOC;

      /* Passage au bloc suivant. */
      bloc = bloc->next;

   }

   return size;
}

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
             )
{
#if 0
   CWB_ArrayBloc *bloc = CWB_NULL_ARRAY_BLOC;
   Int            i    = 0;
   Int            j    = 0;
   Int            k    = 0;
   UChar         *elts = NULL;
   Int            flag = 0;
 
   (Void) i;
   (Void) elts;

   /* Controle de la qualite du tableau. */
   if(anId == CWB_NULL_ARRAY_ID) {
      return CWB_BAD_OBJECT;
   }
 
   /* Affichage du contenu du tableau. */
   PMESSAGE(1, ("---------------------------------------------------"));
   PMESSAGE(1, ("TABLEAU DYNAMIQUE"));
   if(anId->flag > (Bit8) (  CWB_ARRAY_DYNAMIC_MASK
                           | CWB_ARRAY_ALLOC_HEADER_MASK
                           | CWB_ARRAY_NO_FREE_MASK)) {
      PMESSAGE(1, ("   - flag       = Bad value"));
   }
   else if(anId->flag == 0) {
      PMESSAGE(1, ("   - flag       = NULL"));
   }
   else {
      PMESSAGE(-1, ("   - flag       ="));
      if(anId->flag & CWB_ARRAY_DYNAMIC_MASK) {
         PMESSAGE(-1, (" CWB_ARRAY_DYNAMIC"));
         flag = 1;
      }
      if(anId->flag & CWB_ARRAY_ALLOC_HEADER_MASK) {
         if(flag == 1) {
            PMESSAGE(-1, (" |"));
         }
         PMESSAGE(-1, (" CWB_ARRAY_ALLOC_HEADER"));
         flag = 1;
      }
      if(anId->flag & CWB_ARRAY_NO_FREE_MASK) {
         if(flag == 1) {
            PMESSAGE(-1, (" |"));
         }
         PMESSAGE(-1, (" CWB_ARRAY_NO_FREE"));
      }
      PMESSAGE(1, PTRACE_NO_STRING);
   }
   PMESSAGE(1, ("   - eltSize    = %d", (Int) anId->eltSize));
   PMESSAGE(1, ("   - nbElts     = %d", (Int) anId->nbElts));
   PMESSAGE(1, ("   - nbSpaces   = %d", (Int) anId->nbSpaces));

   /* Affichage des blocs. */
   bloc = anId->tabBloc;
   while(bloc != CWB_NULL_ARRAY_BLOC) {
      PMESSAGE(1, ("- - - - - - - - - - - - - - - - - - - - - - - - - -"));
      PMESSAGE(1, ("BLOC %d", i++));
      PMESSAGE(1, ("   - nbElts     = %d", (Int) bloc->nbElts));
      PMESSAGE(1, ("   - nbSpaces   = %d", (Int) bloc->nbSpaces));
      if(bloc->next == CWB_NULL_ARRAY_BLOC) {
         PMESSAGE(1, ("   - next       = CWB_NULL_ARRAY_BLOC"));
      }
      else {
         PMESSAGE(1, ("   - next       = Bloc %d", i));
      }
      if(bloc->nbElts > 0) {
         PMESSAGE(1, ("   - tabElt"));
         for(j = 0; j < (Int) bloc->nbElts; j++) {
            elts = ((UChar *) &(bloc->tabElt)) + (j * anId->eltSize);
            PMESSAGE(-1, ("     * %5d ->", j));
            for(k = 0; k < (Int) anId->eltSize; k++) {
               if(k % 12 == 0) {
                  PMESSAGE(-1, ("\n       "));
               }
               PMESSAGE(-1, ("0x%02x", (Int) elts[k]));
               if(k < (Int) anId->eltSize - 1) {
                  PMESSAGE(-1, (", "));
               }
            }
            PMESSAGE(1, PTRACE_NO_STRING);
         }
      }
      bloc = bloc->next;
   }

   PMESSAGE(1, ("---------------------------------------------------"));
#endif
   return CWB_SUCCESS;
}

/*! @} */
