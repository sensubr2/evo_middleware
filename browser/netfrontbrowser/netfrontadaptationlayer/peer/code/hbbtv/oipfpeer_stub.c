
#include <ebl.h>

/*#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>*/

extern slim_int slimDVBPlusOpenPeer(slim_byte *in_fname, slim_int in_flag);
extern void slimDVBPlusClosePeer(slim_int in_desc);
extern slim_int slimDVBPlusReadPeer(slim_int in_desc, void *out_buf, slim_int in_len);

slim_int slimDVBPlusOpenPeer(slim_byte *in_fname, slim_int in_flag)
{
	return -1;
}

void slimDVBPlusClosePeer(slim_int in_desc)
{
}

slim_int slimDVBPlusReadPeer(slim_int in_desc, void *out_buf, slim_int in_len)
{
	return -1;
}

