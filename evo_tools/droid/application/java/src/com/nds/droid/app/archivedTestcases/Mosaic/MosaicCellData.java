/* ***************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  Mosaic
 *  File Name               :  MosaicSuite.java
 *  Author                  :  Reyna Bai
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Mosaic;

import com.nds.droid.framework.util.TestLog;

public class MosaicCellData{
    private int logicalID;
    private int x;
    private int y;
    private int height;
    private int width;
    
    /**
     *logical cell id when move up from current one.
     */
    private int cellUp;
    
    /**
     *logical cell id when move down from current one.
     */
    private int cellDown;
    
    /**
     *logical cell id when move left from current one.
     */     
    private int cellPrevious;
    
    /**
     *logical cell id when move right from current one.
     */
    private int cellNext;

    public MosaicCellData(int logicalID, int x, int y, int height, int width,
    	int cellUp, int cellDown, int cellPrevious, int cellNext){
        TestLog.debug("enter MosaicCellData init.");
        this.logicalID = logicalID;
        this.x = x;
        this.y = y;
        this.height = height;
        this.width = width;
        this.cellUp = cellUp;
        this.cellDown = cellDown;
        this.cellPrevious = cellPrevious;
        this.cellNext = cellNext;
        TestLog.debug("exit MosaicCellData init.");
    }
    
    public int getLogicalCellID() {
        return logicalID;
    }
    
    public int getX() {
        return x;
    }

    public int getY() {
        return y;
    }

    public int getHeight() {
        return height;
    }
    
    public int getWidth() {
        return width;
    }
    
    public int getCellUp() {
        return cellUp;
    }
    
    public int getCellDown() {
        return cellDown;
    }
    
    public int getCellPrevious() {
        return cellPrevious;
    }
    
    public int getCellNext() {
        return cellNext;
    }    
}