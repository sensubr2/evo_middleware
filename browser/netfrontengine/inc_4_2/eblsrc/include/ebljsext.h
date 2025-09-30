/*
	ebljsext.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file ebljsext.h
*	\brief EBLJSExt.h 
*/

#ifndef EBLJSEXT_H
#define EBLJSEXT_H

#include "ebl.h"
#ifdef EBL_USE_JAVASCRIPT_EXT
SLIM_BEGIN_C_LINKAGE

/*!
 *	\brief <h2>EBL Javascript Extensions</h2>
 *
 *	The following structure contains currently supported data type.
 */

enum eEBLJSParamType_ {
	EBLJS_PARAMTYPE_BOOLEAN = 0,   /*!< boolean */
	EBLJS_PARAMTYPE_INTEGER,       /*!< integer */
	EBLJS_PARAMTYPE_STRING         /*!< string  */ 
};
typedef enum eEBLJSParamType_ eEBLJSParamType;

/*!
 *	\brief <h2>EBL Javascript Extensions</h2>
 *
 *	The following structure contains value of single data type.
 */
struct sEBLJSExtMethodParamBoolean_
{
	slim_bool					fVal;       /*!< boolean value */
};
typedef struct sEBLJSExtMethodParamBoolean_ sEBLJSExtMethodParamBoolean;

struct sEBLJSExtMethodParamInteger_
{
	slim_int					fVal;       /*!< int value */
};
typedef struct sEBLJSExtMethodParamInteger_  sEBLJSExtMethodParamInteger;

struct sEBLJSExtMethodParamString_
{
	slim_char*					fVal;       /*!< string value  */ 
	slim_int					fLength;    /*!< string length */
};
typedef struct sEBLJSExtMethodParamString_ sEBLJSExtMethodParamString;


/*!
 *	\brief <h2>EBL Javascript Extensions</h2>
 *
 *	The following union contains data values and types .
 */
union uEBLJSExtMethodParam_
{
	sEBLJSExtMethodParamBoolean	fBoolean;   /*!< boolean  */ 
	sEBLJSExtMethodParamInteger	fInteger;   /*!< integer  */ 
	sEBLJSExtMethodParamString	fString;    /*!< string   */ 
};
typedef union uEBLJSExtMethodParam_ uEBLJSExtMethodParam;

/*!
 *	\brief <h2>EBL Javascript Extensions</h2>
 *
 *	The following structure descript single method parameters.
 */
struct sEBLJSExtMethodParam_                
{
	eEBLJSParamType				fType;      /*!< parameter type */   
	uEBLJSExtMethodParam			fParam;     /*!< parameter value*/ 
};
typedef struct sEBLJSExtMethodParam_ sEBLJSExtMethodParam;

/*!
 *	\brief <h2>EBL Javascript Extensions</h2>
 *
 *	The following structure descript all method parameters.
 */
struct sEBLJSExtMethodParams_
{
	slim_int					fParamCount;  /*!< parameter count */   
	sEBLJSExtMethodParam*		fParams;      /*!< all parameters  */   
};
typedef struct sEBLJSExtMethodParams_ sEBLJSExtMethodParams;

typedef void* EBLJSExtApp;
typedef void* EBLJSObject;

/*!
 *	\brief Callback function EBLJSExt_CB_ClassNameProc
 *
 *	This callback function is called before a class method is called
 *
 *	\param void
 *	\return class name
 *
 */
typedef slim_char* (*EBLJSExt_CB_ClassNameProc)(void);

/*!
 *	\brief Callback function EBLJSExt_CB_ConstructorProc
 *
 *	This callback function is called when a object of a class is created
 *
 *  \param in_app application
 *  \param in_obj meaningless  
 *	\param self parameter to be passed back to EBL
 *  \param in_params input parameters
 *	\return void
 *
 */
typedef void (*EBLJSExt_CB_ConstructorProc)(EBLJSExtApp in_app, const EBLJSObject in_obj, hEBL self, const sEBLJSExtMethodParams* const in_params);

/*!
 *	\brief Callback function EBLJSExt_CB_MethodProc
 *
 *	This callback function is called when a method of a class is created
 *
 *  \param in_app application
 *  \param in_obj meaningless  
 *	\param self parameter to be passed back to EBL
 *  \param in_params input parameters
 *	\return void
 *
 */
typedef void (*EBLJSExt_CB_MethodProc)(EBLJSExtApp in_app, const EBLJSObject in_obj, hEBL self, const sEBLJSExtMethodParams* const in_params);

/*!
 *	\brief Callback function EBLJSExt_CB_DestructorProc
 *
 *	This callback function is called when a class is destroyed
 *
 *  \param in_app application
 *  \param in_obj meaningless  
 *	\param self parameter to be passed back to EBL
 *	\return void
 *
 */
typedef void (*EBLJSExt_CB_DestructorProc)(EBLJSExtApp in_app, const EBLJSObject in_obj, hEBL self);

/*!
 *	\brief <h2>Sets return value for one method.</h2>
 *
 *	\param self parameter to be passed back to EBL
 *	\param in_app application
 *  \param in_obj meaningless 
 *  \param in_params input parameters
 *	\return void
 *
 */
SLIM_API void EBL_JSExtMethod_SetReturnValue(hEBL self, const EBLJSExtApp in_app, const EBLJSObject in_obj, const sEBLJSExtMethodParam* const in_param);


/*!
 *	\brief <h2>EBL Javascript Extensions</h2>
 *
 *	The following structure contains user defined class methods.
 */
struct sEBLJSExtUserMethod_
{
	slim_char*					fMethodName;		/*!< method name */
	slim_int					fMethodMaxParams;   /*!< method max count of parameters*/ 
	EBLJSExt_CB_MethodProc		fMethodCallBack;    /*!< method call */
};
typedef struct sEBLJSExtUserMethod_ sEBLJSExtUserMethod;


/*!
 *	\brief <h2>EBL Javascript Extensions</h2>
 *
 *	The following structure contains user defined single class.
 */
struct sEBLJSExtUserClass_                         
{
	slim_int					fConstructorMaxParams; /*!< constructor max count of parameters*/
	EBLJSExt_CB_ConstructorProc  fConstructor;          /*!< constructor call     */
	EBLJSExt_CB_DestructorProc	fDestructor;           /*!< destructor call      */
	EBLJSExt_CB_ClassNameProc	fClassNameHandler;     /*!< get class name call  */ 
	slim_int					fMethodCount;          /*!< max count of methods */
	sEBLJSExtUserMethod*			fUserMethods;          /*!< method structure     */
};
typedef struct sEBLJSExtUserClass_ sEBLJSExtUserClass;


/*!
 *	\brief <h2>EBL Javascript Extensions</h2>
 *
 *	The following structure contains user defined classes.
 */
struct sEBLJSExtUserClassFactory_
{
	slim_int					fClassCount;        /*!< count of classes     */
	sEBLJSExtUserClass*			fUserClass;         /*!< user defined classes */
};
typedef struct sEBLJSExtUserClassFactory_ sEBLJSExtUserClassFactory;

/*!
 *	\brief <h2>input user defined class to EBL.</h2>
 *
 *	\param self parameter to be passed back to EBL
 *	\param in_arg application
 *  \param in_jsClassSet user defined class factory 
 *  \param in_relationships relationship between classes
 *	\return register succeeds
 *
 */
SLIM_API slim_bool EBL_JSExt_Register(hEBL self, void* in_arg, const sEBLJSExtUserClassFactory* in_jsClassSet, const slim_char* in_relationships);

SLIM_END_C_LINKAGE
#endif
#endif

