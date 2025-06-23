/* ***************************************************************************
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project/Component            :  davinci/EPGE
*  Task/Module Name    :  com.nds.core.daVinci.Range object implementation
*  File Name                 :  Range.java
*  Author                      :  Avinash Monappa
*  Originated                :  24 Feb 2014
*  Description               :  Contains class used in the multifont implementation. This is a utility class.
*
******************************************************************************/

package com.nds.core.daVinci;

public
class Range
{
    private int start = 0;
    private int end = 0;

    /**
      *<p>Constructor: Takes the start and end value of the unicode range. </p>
      * @param   start    Start Value of the unicode Range
      * @param   end    End Value of the unicode Range
      */
    public
    Range(int start, int end)
    {
        this.start = start;
        this.end = end;
    }

    /**
      * <p>Constructor: Used internally to create a copy of Range object. </p>
      *@param range Range object to be copied
      */
    protected
    Range(Range range)
    {
        this.start = range.start;
        this.end = range.end;
    }
}


