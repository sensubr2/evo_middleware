/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.framework.parser.Parser
 *  File Name           :  Parser.java
 *  Author              :  Prashanthnh
 *
 *****************************************************************************
 */

package com.nds.droid.framework.parser;

import java.io.ByteArrayInputStream;
import java.io.IOException;

/**
 * @author Prashanthnh
 *
 */
public interface Parser {

    public abstract SimpleElement tokenize(ByteArrayInputStream reader) throws IOException;
    /**
     * Overridden Method to accept two integer skip counts
     * one for suite other for test case
     * based on these skip counts, executable suite list and test case list
     * are prepared in xml parser
     */
    public abstract SimpleElement tokenize(ByteArrayInputStream reader, int suiteSkipCount, int tcSkipCount) throws IOException;
    
	/**
	 * Overridden method to skip sequences
	 */
	public SimpleElement tokenize(ByteArrayInputStream byteStream, int sequenceSkipCount) throws IOException;
    public abstract void cleanUp();
}
