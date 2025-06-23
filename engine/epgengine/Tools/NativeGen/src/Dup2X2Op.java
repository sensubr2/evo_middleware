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

class Dup2X2Op implements SignatureOp {
	public static final Dup2X2Op dup2x2Op = new Dup2X2Op ();

	public void apply (JpcTypeInfo inf) throws AnnotateError {
		if (inf.opstypes [inf.opslen-1].iswide ()) {
			if (inf.opstypes [inf.opslen-2].iswide ()) {
				/* form 4 */
				DupX1Op.apply_s (inf);
			} else {
				/* form 2 */
				inf.opstypes [inf.opslen] = inf.opstypes [inf.opslen - 1];
				inf.opstypes [inf.opslen-1] = inf.opstypes [inf.opslen - 2];
				inf.opstypes [inf.opslen-2] = inf.opstypes [inf.opslen - 3];
				inf.opstypes [inf.opslen-3] = inf.opstypes [inf.opslen];
				inf.opslen++;
			}
		} else {
			inf.opstypes [inf.opslen+1] = inf.opstypes [inf.opslen-1];
			inf.opstypes [inf.opslen] = inf.opstypes [inf.opslen-2];
			inf.opstypes [inf.opslen-1] = inf.opstypes [inf.opslen - 3];

			if (inf.opstypes [inf.opslen-3].iswide ()) {
				/* form 3 */

				inf.opstypes [inf.opslen - 2] = inf.opstypes [inf.opslen+1];
				inf.opstypes [inf.opslen - 3] = inf.opstypes [inf.opslen];
			} else {
				/* form 1 */

				inf.opstypes [inf.opslen-2] = inf.opstypes [inf.opslen - 4];
				inf.opstypes [inf.opslen-3] = inf.opstypes [inf.opslen+1];
				inf.opstypes [inf.opslen-4] = inf.opstypes [inf.opslen];
			}

			inf.opslen += 2;
		}
	}
}

