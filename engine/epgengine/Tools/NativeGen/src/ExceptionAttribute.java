/*
   (c) Copyright 1997-2000  Hewlett-Packard Company. All rights reserved.

   The contents of this software are proprietary and confidential to 
   the Hewlett-Packard Company. Use of this information is to be in
   accordance with the terms of the license agreement you entered 
   into with Hewlett-Packard. Individuals having access to this
   software are responsible for maintaining the confidentiality of
   the content and for keeping the software secure when not in use.  
   Transfer to any party is strictly forbidden other than as expressly 
   permitted in writing by Hewlett-Packard Company.  Unauthorized 
   transfer to or possession by any unauthorized party may be a 
   criminal offense.
   
   HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED, 
   INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY, 
   FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
   SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT 
   OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.
   
                HEWLETT-PACKARD COMPANY
                3000 Hanover St.
                Palo Alto, CA  94304
*/

import java.io.*;

public class ExceptionAttribute extends AttributeInfo {

  ExceptionAttribute(DataInputStream di) throws IOException {
    int len = di.readUnsignedShort();
    index = new int[len];
    for (int i = 0; i < len; i++) {
      index[i] = di.readUnsignedShort();
    }
  }

  public void writeOut (DataOutputStream o) throws Exception {
    o.writeShort (attribute_name_index);
    o.writeInt ((int) attribute_length);

	o.writeShort (index.length);
    for (int i = 0; i < index.length; i++) {
      o.writeShort (index[i]);
    }
  }

  public int getLength() {
    return index.length;
  }

  public int getIndex(int i){
    return index[i];
  }

  private int[] index;
}









