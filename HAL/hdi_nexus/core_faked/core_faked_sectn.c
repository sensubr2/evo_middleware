
//#include <common.h>
#include <ucos.h>

/* magnum header files */
#include "bstd.h"
#include "bkni.h"
#include "bdbg.h"

#include "hditype.h"
#include "hdisectn.h"

#ifndef CORE_FAKED_DEBUG_MODULE
#define CORE_FAKED_DEBUG_MODULE
BDBG_MODULE(core_faked);
#endif /* CORE_FAKED_DEBUG_MODULE */

HDI_STATUS CORESetSectionResource(
    UBYTE num_section_filters,
    BOOLEAN hardware_crc
    )
{
	return FEATURE_NOT_IMPLEMENTED ;
}

/* COREGetSectionBuffer() is called by driver in order to get a section buffer to fill */
#define NUM_SECTION_BUFFER_IN_CORE 16
#define	SECTION_BUFFER_SIZE	4096

typedef struct
{
    USHORT section_in_use ;
	USHORT section_size ;
	UBYTE section_buf[ SECTION_BUFFER_SIZE ] ;
} SECTION_BUFFER_T ;

static SECTION_BUFFER_T	gaSectBuf[ NUM_SECTION_BUFFER_IN_CORE ] ;

HDI_STATUS COREGetSectionBuffer(
    USHORT section_size,
    UBYTE **buffer_data_ptr_p,
    TAG *section_buffer_id_p
    )
{
    ULONG ul_section_buf_id ;
	SECTION_BUFFER_T *pSectBuf ;

	if( SECTION_BUFFER_SIZE < section_size )
    {
		return BUFFER_NOT_AVAILABLE ;
	}

    BKNI_EnterCriticalSection( ) ;

    for( ul_section_buf_id = 0, pSectBuf = 0 ;
         ul_section_buf_id < NUM_SECTION_BUFFER_IN_CORE;
         ul_section_buf_id += 1
       )
    {
        if( !gaSectBuf[ ul_section_buf_id ].section_in_use )
        {
            pSectBuf = &gaSectBuf[ ul_section_buf_id ] ;

            pSectBuf->section_in_use = 1 ;
            break ;
        }
    }

    BKNI_LeaveCriticalSection( ) ;

    if( !pSectBuf )
    {
        BDBG_WRN( ( "COREGetSectionBuffer: failed to find free buffer" ) ) ;
        return BUFFER_NOT_AVAILABLE ;
    }

    BDBG_MSG( ( "COREGetSectionBuffer: reserving buffer %d", ul_section_buf_id ) ) ;

    pSectBuf->section_size = section_size ;

    *buffer_data_ptr_p = ( UBYTE * )pSectBuf->section_buf ;
	*section_buffer_id_p = ( TAG )ul_section_buf_id ;

    return OK ;
}

HDI_STATUS CORERetrieveSectionBuffer(
    TAG section_buffer_id_tag,
    USHORT *section_size_p,
    UBYTE **buffer_data_ptr_p
    )
{
	ULONG ul_section_buf_id ;
	SECTION_BUFFER_T *pSectBuf ;

    ul_section_buf_id = ( ULONG )section_buffer_id_tag ;

	if( NUM_SECTION_BUFFER_IN_CORE <= ul_section_buf_id )
    {
		return BUFFER_NOT_AVAILABLE ;
	}

    BDBG_MSG( ( "CORERetrieveSectionBuffer: using buffer %d", ul_section_buf_id ) ) ;

	pSectBuf = &gaSectBuf[ ul_section_buf_id ] ;

    *section_size_p = pSectBuf->section_size ;
	*buffer_data_ptr_p = pSectBuf->section_buf ;

	return OK ;
}

HDI_STATUS COREFreeSectionBuffer(
    TAG section_buffer_id_tag
    )
{
	ULONG ul_section_buf_id ;
	SECTION_BUFFER_T *pSectBuf ;

    ul_section_buf_id = ( ULONG )section_buffer_id_tag ;

	if( NUM_SECTION_BUFFER_IN_CORE <= ul_section_buf_id )
    {
		return BUFFER_NOT_AVAILABLE ;
	}

    BDBG_MSG( ( "COREFreeSectionBuffer: freeing buffer %d", ul_section_buf_id ) ) ;

	pSectBuf = &gaSectBuf[ ul_section_buf_id ] ;

	pSectBuf->section_size = 0 ;
    pSectBuf->section_in_use = 0 ;

    return OK ;
}

