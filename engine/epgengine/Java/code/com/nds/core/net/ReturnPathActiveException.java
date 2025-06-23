/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VmEngine
*  Task/Module Name    :  com.nds.core.net.ReturnPathActiveException
*  File Name           :  ReturnPathActiveException.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CoulS  $$Date:   Nov 08 2002 15:32:58  $
*
******************************************************************************/

package com.nds.core.net;

import com.nds.buildconfig.BuildConfig;


/**
 * This exception is raised from the <code>ReturnPathConnection</code> object when
 * an attempt is made to perform a configuration action which requires the network
 * interface to be in a disconnected state, and the network connection is currently live.
 */
public 
class ReturnPathActiveException extends RuntimeException
{
		private int exceptionID;	
									
		/* Exception ID -PSTN Return path is in use
		**/ 
		public static final int RETURN_PATH_IN_USE			=	0X0002;
		
		/**
		 * Exception ID -PSTN Return path is not cnfiguard
		**/ 
		public static final int RETURN_PATH_NOT_CONFIGURED	=	0X0004;
		
		/**
		 * Exception ID -PSTN Return path is not connected
		**/
		public static final int RETURN_PATH_NOT_CONNECTED	=	0X0008;
	
		/**
		 * Exception ID -PSTN Return path Interface not available
		**/
		public static final int RETURNPATH_INTERFACE_NOT_AVAILABLE	=	15;
	
		/**
		 * Exception ID -PSTN Return path connection is in progress
		**/
		public static final int RETURNPATH_PATH_CONFIG_PROGRESS =	1021;
	
		public
		ReturnPathActiveException()
		{
			super();
			exceptionID = 0;
		}
		
		public
		ReturnPathActiveException(final String msg)
		{
			super( msg );
		}
			
	
		public
		ReturnPathActiveException(final int exceptionID)
		{
			super(getMessage(exceptionID));
			this.exceptionID = exceptionID;		
		}
				
		/**
		 * Gets the exception ID
		 * 
		 * @return        exception identifier
		 */
		public int getExceptionID() 
		{
			return this.exceptionID;
		}
		/** 
		* Get Exception message of the ID specified
		*
		*@ param exceptionID     exception identifier.
		*@ return String Message    message describing the exception.
		*
		*/
		public static String getMessage(final int exceptionID) {
			String message = null;

			if (BuildConfig.IS_DEBUG_BUILD) {
				switch (exceptionID) {

				case RETURN_PATH_IN_USE:
					message = "PSTN RETURN PATH IN USE";
					break;
				case RETURN_PATH_NOT_CONFIGURED:
					message = "PSTN RETURNPATH NOT CONFIGURED";
					break;
				case RETURN_PATH_NOT_CONNECTED:
					message = "RETURNPATH NOT CONNECTED";
					break;
				case RETURNPATH_INTERFACE_NOT_AVAILABLE:
					message = "PSTN RETURNPATH INTERFACE NOT AVAILABLE";
					break;			
				case RETURNPATH_PATH_CONFIG_PROGRESS:
					message = "PSTN RETURNPATH CONFIG PROGRESS";
					break;
					
				default:
					break;
				}
			}
			
			return message;
		}
			
	}
