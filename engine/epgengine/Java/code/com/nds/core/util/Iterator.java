/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.util
 *  File Name           :  Iterator.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.util;

/**
 * <p>
 * Iterator interface describes the interface for navigating through an iterator
 * </p>
 */
public interface Iterator {
    
    /**
     * Returns true if the iteration has more elements. 
     * @return true if the iterator has more elements.
     */
    boolean hasNext();

    /**
     * Returns the next element in the iteration.
     *
     * @return the next element in the iteration.
   	 * @throws <code>NoSuchElementException</code> if there is no such element.
     */
    Object next();

}
