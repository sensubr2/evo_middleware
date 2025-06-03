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
import java.util.*;

public class CPInterfaceMethodrefInfo extends CPMemberInfo {

	private MethodInfo my_method;
	private int omt_index = MethodInfo.OMT_UNINIT;

	CPInterfaceMethodrefInfo(DataInputStream di) throws IOException {
		super(di);
		tag = CONSTANT_InterfaceMethodref;
	}
	public void link(Hashtable namespace) {
		super.link(namespace);
		my_method = my_class.getMethod(member_name, member_sig);
		Debug.assert(my_method != null, "didn't find intmethod");
		Debug.link("linked int method " + member_name);
	}

	public MethodInfo getMethod() {
		return my_method;
	}

	public void linkToOMT() {
		omt_index = my_class.getOMTIndex(my_method.getName(),
										my_method.getDescriptor());
	}

	public int getOMTIndex() {
		return omt_index;
	}
}


