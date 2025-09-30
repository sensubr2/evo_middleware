#ifndef DBUG_H
#define DBUG_H

//#include <MHAP_CORE.h>


/*
#ident "@(#)DBUG_MT/h/dbug.h $Revision: 1.1 $ $Date: 2009/03/24 16:41:40 $ Canal+Technologies"
*/

/******************************************************************************
 *			   *
 *							N O T I C E		  *
 *			   *
 *			   Copyright Abandoned, 1987, Fred Fish		*
 *			   *
 *			   *
 * This previously copyrighted work has been placed into the  public	 *
 * domain  by  the  author  and  may be freely used for any purpose,	 *
 * private or commercial.			*
 *			   *
 * Because of the number of inquiries I was receiving about the  use	 *
 * of this product in commercially developed works I have decided to	 *
 * simply make it public domain to further its unrestricted use.   I	 *
 * specifically  would  be  most happy to see this material become a	 *
 * part of the standard Unix distributions by AT&T and the  Berkeley	 *
 * Computer  Science  Research Group, and a standard part of the GNU	 *
 * system from the Free Software Foundation.		 *
 *			   *
 * I would appreciate it, as a courtesy, if this notice is  left  in	 *
 * all copies and derivative works.  Thank you.		 *
 *			   *
 * The author makes no warranty of any kind  with  respect  to  this	 *
 * product  and  explicitly disclaims any implied warranties of mer-	 *
 * chantability or fitness for any particular purpose.		*
 *			   *
 ******************************************************************************
 */

/*
 *  FILE
 *
 * dbug.h	user include file for programs using the dbug package
 *
 *  DESCRIPTION
 *
 * Programs which use the dbug package must include this file.
 * It contains the appropriate macros to call support routines
 * in the dbug runtime library.
 *
 * To disable compilation of the macro expansions define the
 * preprocessor symbol "DBUG_OFF".  This will result in null
 * macros expansions so that the resulting code will be smaller
 * and faster.  (The difference may be smaller than you think
 * so this step is recommended only when absolutely necessary).
 * In general, tradeoffs between space and efficiency are
 * decided in favor of efficiency since space is seldom a
 * problem on the new machines).
 *
 * All externally visible symbol names follow the pattern
 * "_db_xxx..xx_" to minimize the possibility of a dbug package
 * symbol colliding with a user defined symbol.
 *
 * The DBUG_<N> style macros are obsolete and should not be used
 * in new code.  Macros to map them to instances of DBUG_PRINT
 * are provided for compatibility with older code.  They may go
 * away completely in subsequent releases.
 *
 *  AUTHOR
 *
 * Fred Fish
 * (Currently employed by Motorola Computer Division, Tempe, Az.)
 * hao!noao!mcdsun!fnf
 * (602) 438-3614
 *
 */

/*
 * Internally used dbug variables which must be global.
 */


/*
 * Macros de definitions d'interface
 */
#if (defined(__STDC__) || defined(__cplusplus))
#define __DBUG_PARAM(x) x
#else
#define __DBUG_PARAM(x) ()
#endif	/* (defined(__STDC__) ||
* defined(__cplusplus)) */

#if (defined(WIN32) || defined(CROSSNT)) && (defined(GENERE_DLL))
#ifdef __cplusplus
#define PORTEE extern "C" __declspec(dllimport)
#else
#define PORTEE extern  __declspec(dllimport)
#endif
#else  /* WIN32 */
#ifdef __cplusplus
#define PORTEE extern "C"
#else
#define PORTEE extern
#endif
#endif  /* WIN32 */


/*
 * A partir de la version reentrante, la prise en compte des
 * long jump est differente : on encapsule la structure de long-jump
 * avec des informations permettant une restitution correcte du
 * contexte de retour
 */
#include <setjmp.h>
#define __DB__OS_STRUCT_LONGJUMP jmp_buf

typedef struct
{
	__DB__OS_STRUCT_LONGJUMP __db_partie_systeme;
int jmplevel;
const char *jmpfunc;
const char *jmpfile;
void *stack_on_jump;
} DBG_JMP_BUF;

/*
 * Prototype des fonctions d'affichage et de flush
 */
typedef void (*t_DbugOutputStringF) __DBUG_PARAM((char *OutputString));
typedef void (*t_DbugOutputFlushF) __DBUG_PARAM((void));

#ifdef PROJECT_USES_DBUG_TRACES

PORTEE void DbugStbInit __DBUG_PARAM((void));

PORTEE void _db_define_output_func __DBUG_PARAM((t_DbugOutputStringF fos));
PORTEE void _db_define_flush_func __DBUG_PARAM((t_DbugOutputFlushF ff));


#else

#define DbugStbInit() (void) 0
#define _db_define_output_func(x) (void) 0
#define _db_define_flush_func(x) (void) 0

#endif

#ifdef PROJECT_USES_DBUG_TRACES

PORTEE int	  _db_on_mt_ __DBUG_PARAM((void)); /* TRUE if debug currently enabled */
PORTEE FILE	*_db_fp_mt_ __DBUG_PARAM((void)); /* Current debug output stream */
/* surcharge des long-jump */
PORTEE void *_db_setjmp_mt_ __DBUG_PARAM((DBG_JMP_BUF *buf));
PORTEE void *_db_longjmp_mt_ __DBUG_PARAM((DBG_JMP_BUF *buf));

/*
 * Pour le mode reentrant, on definit une fct specifique
 * qui ne sera presente que dans la version mt de la
 * lib dbug. Cette fonction est appelee par la
 * macro DBUG_MT qui est ajoutee dans toutes les
 * autres macros.
 * Cela permettra, si au moins 1 module est compile en
 * mode mt, d'etre sur de prendre la bonne librairie.
 */
PORTEE void _db_set_mt_ __DBUG_PARAM((void));

#define DBUG_MT _db_set_mt_()
/*
 * Macros specifiques en mt
 */
#define DBUG_OUTPUT_FUNC(fos) _db_define_output_func(fos)

#define DBUG_FLUSH_FUNC(ff) _db_define_flush_func(ff)

#define DBUG_FILE (_db_fp_mt_())
#define DBUG_EXECUTE(keyword,a1) \
	{if (_db_on_mt_()) {if (_db_keyword_ (keyword)) { a1 }}}
#define DBUG_PRINT(keyword,arglist) \
	{if (_db_on_mt_()) {_db_pargs_(__LINE__,keyword); _db_doprnt_ arglist;}}

#if (defined(__STDC__) || defined(__cplusplus))
#define DBUG_ASSERT(condition) \
	{if ((_db_on_mt_()) && !(condition)) {\
			_db_pargs_(__LINE__,DBUG_assert);\
			_db_doprnt_(DBUG_asrtstr,__LINE__,__FILE__,#condition);\
			exit(1);\
		}\
	}
#else
#define DBUG_ASSERT(condition) \
	{if ((_db_on_mt_()) && !(condition)) {\
			_db_pargs_(__LINE__,DBUG_assert);\
			_db_doprnt_(DBUG_asrtstr,__LINE__,__FILE__,"condition");\
			exit(1);\
		}\
	}
#endif	/* __STDC__ || __cplusplus */

#define DBUG_SETJMP(a1) setjmp ( ( __DB__OS_STRUCT_LONGJUMP*)_db_setjmp_mt_( &a1))
#define DBUG_LONGJMP(a1,a2) longjmp (( __DB__OS_STRUCT_LONGJUMP*)_db_longjmp_mt_( &a1), a2)

/*
 * Definition du module par defaut
 */
#ifndef DBUG_MODULE_NAME
#define DBUG_MODULE_NAME ""
#endif

#define __DBUG_MODULE_NAME DBUG_MODULE_NAME

/*
 * les variables
 */
PORTEE int _db_on_; /* flag dbug ON/OFF. Mis a vrai lors PUSH */
PORTEE FILE *_db_fp_; /* fichier de trace. stderr ou :o du PUSH */
PORTEE const char *_db_process_; /* Name of current process */
/*
 * les fonctions
 */
typedef const char *t_dbug_const_char_ptr;

/* Accept/reject keyword */
PORTEE int _db_keyword_ __DBUG_PARAM((const char *keyword));
/* Push state, set up new state */
PORTEE void _db_push_ __DBUG_PARAM((const char *control));
/* Pop previous debug state */
PORTEE void _db_pop_ __DBUG_PARAM((void));
/* New user function entered */

PORTEE void _db_enter_ __DBUG_PARAM((const char *_func_,
									 const char *_file_,
									 int _line_,
									 t_dbug_const_char_ptr *_sfunc_,
									 t_dbug_const_char_ptr *_sfile_,
									 int *_slevel_,
									 char ***_sframep_
									));

PORTEE void _db_push_module_ __DBUG_PARAM((const char *_nom_module_,
		t_dbug_const_char_ptr *_snom_module_));
PORTEE void _db_pop_module_ __DBUG_PARAM((t_dbug_const_char_ptr *_snom_module_));
/* User function return */
PORTEE void _db_return_ __DBUG_PARAM((int _line_,
									  t_dbug_const_char_ptr *_sfunc_,
									  t_dbug_const_char_ptr *_sfile_,
									  int *_slevel_
									 ));
/* Remember args for line */
PORTEE void _db_pargs_ __DBUG_PARAM((int _line_,
									 const char *keyword));
/* Print debug output */
PORTEE void _db_doprnt_ __DBUG_PARAM((const char *format,
									  ...));
/* surcharge des long-jump */
PORTEE void _db_setjmp_ __DBUG_PARAM((void));
PORTEE void _db_longjmp_ __DBUG_PARAM((void));

/**
 * Partie ajoutee pour normaliser les fonctions de debugging
 *
 * Ces chaines de carateres sont des mots cles a utiliser
 * dans les commandes du type DBUG_PRINT.
 * Elles normalisent les tentatives de trace futures.
 **/
extern char	 DBUG_args[]; /* pour imprimer les arguments en entree */
	extern char	 DBUG_error[]; /* pour afficher un message d'erreur de DBUG */
		extern char	 DBUG_test[]; /* pour afficher les valeurs de test */
			extern char	 DBUG_return[]; /* pour afficher les valeurs retounees */
				extern char	 DBUG_assert[]; /* pour afficher un assert */
					extern char	 DBUG_asrtstr[]; /* la chaine utilisee dans le DBUG_ASSERT */


#if defined(__cplusplus)
						/*
						 * En C++ : comme on peut sortir d'une procedure par une
						 * exception, il faut pouvoir signaler a la lib dbug un tel
						 * phenomene pour qu'elle ne se plante pas dans le traitement
						 * des profondeurs (imbrication). La solution est d'instancier
						 * une classe dont le constructeur fait appel a _db_enter_ et
						 * le destructeur fait appel a _db_return_. La macros DBUG_ENTER
						 * n'a plus qu'a instancier la classe. La destruction est
						 * automatique a la sortie : le DBUG_RETURN devient tout simple
						 *{{
						 */

						class db_C_stack
						{

	public :
							db_C_stack(const char *a, const char* Module , const char* File , int Line)
					{
						_return_line = 0;
						DBUG_MT ;
						_db_push_module_(Module, &_db_module_name_);
						_db_enter_(a, File, Line, &_db_func_, &_db_file_,
								   &_db_level_, &_db_framep_);
					}

~db_C_stack()
{
	DBUG_MT ;
	_db_return_(_return_line, &_db_func_, &_db_file_,
				&_db_level_);
	_db_pop_module_(&_db_module_name_);
}

inline void setLine(int line)
{
	_return_line = line;
} ;

private :
char *_db_func_;
char *_db_file_;
char *_db_module_name_;
char **_db_framep_;
int  _db_level_;
int  _return_line;
db_C_stack(const db_C_stack&) {};

db_C_stack& operator=(const db_C_stack&)
{
	return(*this);
} ;
};

#define DBUG_ENTER(a) \
	auto db_C_stack _db_c_enter_ (a,__DBUG_MODULE_NAME,__FILE__,__LINE__) ;
#define DBUG_LEAVE _db_c_enter_.setLine(__LINE__)
#define DBUG_RETURN(a1) return (DBUG_LEAVE , (a1))
#define DBUG_VOID_RETURN {DBUG_LEAVE; return;}
/* }} -- fin C++ */
#else
						/*dbug.h
						 * en c normal
						 *{{
						 */
#define DBUG_ENTER(a) \
	auto const char *_db_func_; auto const char *_db_file_; auto int _db_level_; \
	auto const char *_db_module_name_; \
	auto char **_db_framep_; \
	DBUG_MT ; \
	_db_push_module_(__DBUG_MODULE_NAME, &_db_module_name_); \
	_db_enter_ (a,__FILE__,__LINE__,&_db_func_,&_db_file_,&_db_level_, \
				&_db_framep_)

#define DBUG_LEAVE \
	(_db_return_ (__LINE__, &_db_func_, &_db_file_, &_db_level_ \
				 ),\
	 _db_pop_module_(&_db_module_name_))
#define DBUG_RETURN(a1) return (DBUG_LEAVE, (a1))
#define DBUG_VOID_RETURN {DBUG_LEAVE; return;}
						/* }} -- fin c normal */
#endif


#define DBUG_2(keyword,format) \
	DBUG_PRINT(keyword,(format)) /* Obsolete */
#define DBUG_3(keyword,format,a1) \
	DBUG_PRINT(keyword,(format,a1)) /* Obsolete */
#define DBUG_4(keyword,format,a1,a2) \
	DBUG_PRINT(keyword,(format,a1,a2)) /* Obsolete */
#define DBUG_5(keyword,format,a1,a2,a3) \
	DBUG_PRINT(keyword,(format,a1,a2,a3)) /* Obsolete */
#define DBUG_PUSH(a1) _db_push_ (a1)
#define DBUG_POP() _db_pop_ ()

#define DBUG_PROCESS(a1) (_db_process_ = a1)


/*]]]] -- fin tronc commun */

/*]]]]]]]] -- fin dbug on */
#else
/*
 * -----------------------------------------------------------
 * -----------------------------------------------------------
 *  Mode DEBUG OFF ( soit DBUG_OFF defini )
 * -----------------------------------------------------------
 * -----------------------------------------------------------
 *[[[[[[[[
 */
/*
 * Toutes les macrons sont definies vides
 */
#define DBUG_OUTPUT_FUNC(fos)
#define DBUG_FLUSH_FUNC(ff)
#define DBUG_ENTER(a1)
#define DBUG_RETURN(a1) return(a1)
#define DBUG_VOID_RETURN return
#define DBUG_EXECUTE(keyword,a1)
#define DBUG_PRINT(keyword,arglist)
#define DBUG_2(keyword,format) /* Obsolete */
#define DBUG_3(keyword,format,a1) /* Obsolete */
#define DBUG_4(keyword,format,a1,a2) /* Obsolete */
#define DBUG_5(keyword,format,a1,a2,a3) /* Obsolete */
#define DBUG_PUSH(a1)
#define DBUG_POP()
#define DBUG_PROCESS(a1)
#define DBUG_FILE (stderr)
#define DBUG_SETJMP setjmp
#define DBUG_LONGJMP longjmp
#define DBUG_ASSERT(condition)

#endif /*]]]]]]]] Mode DBUG on*/



#endif	/* DBUG_H */
