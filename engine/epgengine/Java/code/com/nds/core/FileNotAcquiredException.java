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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.CoreFile object implementation
*  File Name           :  CoreFile.java
*  Author              :  James Wilson
*  Originated          :  James Wilson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   Couls  $$Date:   22 Apr 2002 08:12:14  $
*
******************************************************************************/

package com.nds.core;

/**
 * This exception is raised from the <code>CoreFile</code> class, whenever an
 * attempt is made to extract a <code>FileInputStream</code> or java <code>File</code>
 * object, when the underlying file has not, or could not be acquired by the asynchronous
 * file system.
 */ 
public class FileNotAcquiredException extends Exception
{
  public FileNotAcquiredException()
  {
    super();
  }

  public FileNotAcquiredException(String s)
  {
    super(s);
  }

}

