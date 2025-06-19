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

/* disjoint, sorted list of instruction blocks in a subroutine */
class Block {
	int start;
	int end;

	Block(int start, int end) {
		this.start = start;
		this.end = end;
	}

	Block insert_block (Vector blocks) {
		Block b = this;
		Block next = find_block (blocks, start);

		if (next == null) {
			blocks.addElement (b);
		} else if (b.end == next.start) {
			next.start = b.start;
			b = next;
		} else
			blocks.insertElementAt (b, blocks.indexOf (next));

		/* coalesce */
		int idx = blocks.indexOf (b);
		while (idx-- > 0) {
			next = (Block) blocks.elementAt (idx);

			if (next.end == b.start) {
				next.end = b.end;
				blocks.removeElement (b);
				b = next;
			} else {
				break;
			}
		}

		return b;
	}

	/* returns next or containing block */
	static Block find_block (Vector blocks, int jpc) {
		for (int i = 0; i< blocks.size(); i++) {
			Block b = (Block) blocks.elementAt (i);

			if (b.end > jpc)
				return b;
		}

		return null;
	}

	boolean contains (int jpc) {
		return (start <= jpc && jpc < end);
	}

	boolean contains (Block b) {
		return (start <= b.start && b.end <= end);
	}

	public String toString () {
		return "block: " + start + " - " + end;
	}
};

