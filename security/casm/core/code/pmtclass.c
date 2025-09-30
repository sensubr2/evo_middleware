
/* General includes */
#include "type.h"

/* API includes */
#include "apicagen.h"

/* Intramodule includes */
#include "n3t008.h"
#include "ca_core.h"
#include "pmtclass.h"

#ifdef CI_SUPPORT
extern BOOLEAN CheckCamCaId(USHORT ca_system_id);
#endif
extern BOOLEAN CheckNdsCaId(USHORT ca_system_id);


const UBYTE *FindDescriptor(const UBYTE *p_descriptor, USHORT descriptors_length,
    UBYTE descriptor_tag)
{
    DESCRIPTOR_HEADER *p_descriptor_header;
    const UBYTE *end_of_descriptor = p_descriptor + descriptors_length;

    while (p_descriptor < end_of_descriptor)
    {
        p_descriptor_header = (DESCRIPTOR_HEADER *)p_descriptor;

        if (p_descriptor_header->tag == descriptor_tag)
        {
            return p_descriptor;
        }
        /* advance pointer to next descriptor in descriptor loop */
        p_descriptor += p_descriptor_header->length + SIZEOF_DESCRIPTOR_HEADER;
    }

    return NULL;
}

CA_DESCRIPTOR *FindCaDescriptor(const UBYTE *p_descriptor, USHORT descriptors_length,
    USHORT ca_system_id, BOOLEAN *other_CA_system_found)
{
    CA_DESCRIPTOR *return_ca_descriptor = NULL;
    CA_DESCRIPTOR *p_ca_descriptor;
    /*
     * WARNING:: other_CA_system_found retains value with which function is entered
     *           if no other CA system descriptor is found, set to TRUE otherwise.
     */
    while ((p_descriptor = FindDescriptor(p_descriptor, descriptors_length, DT_CA)) != NULL)
    {
        p_ca_descriptor = (CA_DESCRIPTOR *)p_descriptor;

        if((GET_USHORT(p_ca_descriptor->CA_system_ID)) == ca_system_id)
        {
#ifdef IGNORE_CA_DESC_PRIVATE_DATA_CHECK
            /*
             *  CQ 484273 - DBS verifier requires CA descrptior with private databyte to playback the NSA encrypted 
             *  content(PDL assets) that is downloaded to the STB. The private_data_byte check is required only in Sony
             *  Passage system and all other case, core can ignore this private_data_byte check. Please refer the below link
             *  for more details
             *
             *  1. STBD-DSN-1544 Playback of NSA encrypted on the STB
             *  2. http://doogle/worksitemp/dispatch?objectId=!V3!ILDMPRODUCTION1!C!D$171120!&operation=linkZoom&datasource=document 
             *  3. Core 3.1 Sony Passage check-in by Walkri
             *
             */

             return_ca_descriptor = p_ca_descriptor;
             break;
             
#else
            /*
             * PASSAGE: Only a match for the 'normal' CA_descriptor if:
             *    1. There is no private data
             *    2. Or the first byte of the private data is 0
             *    3. Or the first byte of the private data is NOT 1 or 2.
             *
             * 'C' expression short circuiting stops us accessing out of bounds data.
             */
            if ((p_ca_descriptor->length < 5) ||                         /* No private data */
                (p_ca_descriptor->private_data_byte[0] < 1) ||     /* Data is 0 */
                (p_ca_descriptor->private_data_byte[0] > 2))        /* data is unsigned ! */
            {
                return_ca_descriptor = p_ca_descriptor;
                break;
            }
#endif 
        }
#ifdef BISS_SUPPORT
		else if((GET_USHORT(p_ca_descriptor->CA_system_ID)) == BISS_CA_SYSTEM_ID)
		{
			return_ca_descriptor = p_ca_descriptor;
			break;
		}
#endif /*BISS_SUPPORT*/
        else
        {
            *other_CA_system_found = TRUE;
        }

        p_descriptor += p_ca_descriptor->length + SIZEOF_DESCRIPTOR_HEADER;
    }

    if (return_ca_descriptor != NULL)
    {
        *other_CA_system_found = FALSE;        
    }

    return return_ca_descriptor;
}

CA_DESCRIPTOR *FindOtherNDSCaDescriptor(const UBYTE *p_descriptor, USHORT descriptors_length,
    BOOLEAN *other_CA_system_found)
{
    CA_DESCRIPTOR *return_ca_descriptor = NULL;
    CA_DESCRIPTOR *p_ca_descriptor;

    /*
     * WARNING:: other_CA_system_found retains value with which function is entered
     *           if no other CA system descriptor is found, set to TRUE otherwise.
     */
    while ((p_descriptor = FindDescriptor(p_descriptor, descriptors_length, DT_CA)) != NULL)
    {
        p_ca_descriptor = (CA_DESCRIPTOR *)p_descriptor;

        if (CheckNdsCaId(GET_USHORT(p_ca_descriptor->CA_system_ID)) == TRUE)
        {
#ifdef IGNORE_CA_DESC_PRIVATE_DATA_CHECK
            /*
             *  CQ 484273 - DBS verifier requires CA descrptior with private databyte to playback the NSA encrypted 
             *  content(PDL assets) that is downloaded to the STB. The private_data_byte check is required only in Sony
             *  Passage system and all other case, core can ignore this private_data_byte check. Please refer the below link
             *  for more details
             *
             *  1. STBD-DSN-1544 Playback of NSA encrypted on the STB
             *  2. http://doogle/worksitemp/dispatch?objectId=!V3!ILDMPRODUCTION1!C!D$171120!&operation=linkZoom&datasource=document 
             *  3. Core 3.1 Sony Passage check-in by Walkri
             *
             */

            return_ca_descriptor = p_ca_descriptor;
            *other_CA_system_found = FALSE;
            break;

#else
            /*
             * PASSAGE: Only a match for the 'normal' CA_descriptor if:
             *    1. There is no private data
             *    2. Or the first byte of the private data is 0
             *    3. Or the first byte of the private data is NOT 1 or 2.
             *
             * 'C' expression short circuiting stops us accessing out of bounds data.
             */
            if ((p_ca_descriptor->length < 5) ||                         /* No private data */
                (p_ca_descriptor->private_data_byte[0] < 1) ||     /* Data is 0 */
                (p_ca_descriptor->private_data_byte[0] > 2))        /* data is unsigned ! */
            {
                return_ca_descriptor = p_ca_descriptor;
                *other_CA_system_found = FALSE;
                break;
            }
#endif
        }
        else
        {
            *other_CA_system_found = TRUE;
        }

        p_descriptor += p_ca_descriptor->length + SIZEOF_DESCRIPTOR_HEADER;
    }

    return return_ca_descriptor;
}

#ifdef VG_SESSION_SUPPORT
CA_DESCRIPTOR *FindPassageDescriptor(const UBYTE *p_descriptor, USHORT descriptors_length)
{
    CA_DESCRIPTOR *return_ca_descriptor = NULL;
    CA_DESCRIPTOR *p_ca_descriptor;
    while ((p_descriptor = FindDescriptor(p_descriptor, descriptors_length, DT_CA)) != NULL)
    {
        p_ca_descriptor = (CA_DESCRIPTOR *)p_descriptor;
        {
            if ((p_ca_descriptor->length > 4) &&                         /* Must have private data */
                ((p_ca_descriptor->private_data_byte[0] == 1) ||     /* Data is 1 or 2 */
                (p_ca_descriptor->private_data_byte[0] == 2)) )
            {
                return_ca_descriptor = p_ca_descriptor;
                break;
            }
        }
        p_descriptor += p_ca_descriptor->length + SIZEOF_DESCRIPTOR_HEADER;
    }
    return return_ca_descriptor;
}
#else
CA_DESCRIPTOR *FindPassageDescriptor(const UBYTE *p_descriptor, USHORT descriptors_length,
	                                                       USHORT ca_system_id)
{
    CA_DESCRIPTOR *return_ca_descriptor = NULL;
    CA_DESCRIPTOR *p_ca_descriptor;
    /*     * WARNING:: other_CA_system_found retains value with which function is entered
      *           if no other CA system descriptor is found, set to TRUE otherwise.
      */
    while ((p_descriptor = FindDescriptor(p_descriptor, descriptors_length, DT_CA)) != NULL)
    {
        p_ca_descriptor = (CA_DESCRIPTOR *)p_descriptor;
        if (GET_USHORT(p_ca_descriptor->CA_system_ID) == ca_system_id)
        {
            /*
              * PASSAGE: Only a match for the Passage CA_descriptor if:
              *    1. There is 1 or more bytes of private data
              *    2. And the first byte of the private data is 1 or 2
              *
              * 'C' expression short circuiting stops us accessing out of bounds data.
              * NOTE: The verifier does not care about the Passage mode.
              */
            if ((p_ca_descriptor->length > 4) &&                         /* Must have private data */
                ((p_ca_descriptor->private_data_byte[0] == 1) ||     /* Data is 1 or 2 */
                (p_ca_descriptor->private_data_byte[0] == 2)) )
            {
                return_ca_descriptor = p_ca_descriptor;
                break;
            }
        }
        p_descriptor += p_ca_descriptor->length + SIZEOF_DESCRIPTOR_HEADER;
    }
    return return_ca_descriptor;
}
#endif

/*
void PMT_UpdateAccessControl(PMT_ACCESS *pmt, const CA_PSI_TABLE_ACCESS *control)
{
    pmt->control = control;
}
*/
#ifdef CA_INTERFACE_VERSION_1_1
#if 0
UBYTE *PMT_OpenAccess(TAG pmt_context, USHORT ca_id)
{
    /* persistant attributes */
    static USHORT program_number = 0;
    static UBYTE pmt_version_number = 0;

    USHORT this_program_number;
    UBYTE this_pmt_version;

    if ((program_map_section = CORE_LockSISubTable(pmt_context)) != NULL)
    {
        pmt->program_map_section = program_map_section;
        this_program_number = PMT_USHORT(program_map_section, PROGRAM_NUMBER);
        pmt->program_changed = this_program_number != program_number;
        program_number = this_program_number;

        this_version_number = PMT_UBYTE(program_map_section, VERSION_NUMBER);
        pmt->pmt_version_update = this_pmt_version != pmt_version_number;
        pmt_version_number = this_pmt_version;

        /* pmt->version_number = PMT_UBYTE(program_map_section, VERSION_NUMBER); */
        pmt->end_of_section = program_map_section + PMT_USHORT(program_map_section, SECTION_LENGTH)
            - SIZEOF_CRC_32;

        pmt->program_info_length = PMT_USHORT(program_map_section, PROGRAM_INFO_LENGTH);
        pmt->CA_system_ID = ca_id;
        start_of_outer_descriptors = program_map_section + OUTER_DESCRIPTORS_PMT_BYTE_OFFSET;
        pmt->first_es_info_loop = start_of_outer_descriptors + pmt->program_info_length;
        pmt->default_CA_descriptor = FindCaDescriptor((CA_DESCRIPTOR *)start_of_outer_descriptors,
            pmt->first_es_info_loop, ca_id);

        return program_map_section;
    }

    return NULL;
}
#endif
#else
#if 0
UBYTE *PMT_OpenAccess(PMT_ACCESS *pmt, USHORT ca_id)
{
    /* persistant attributes */
    static USHORT program_number = 0;
    static UBYTE pmt_version_number = 0;

    UBYTE *program_map_section;
    UBYTE *start_of_outer_descriptors;
    USHORT this_program_number;
    UBYTE this_pmt_version;

    if ((program_map_section = CORE_LockPSITable(pmt->control)) != NULL)
    {
        pmt->program_map_section = program_map_section;
        this_program_number = PMT_USHORT(program_map_section, PROGRAM_NUMBER);
        pmt->program_changed = this_program_number != program_number;
        program_number = this_program_number;

        this_pmt_version = PMT_UBYTE(program_map_section, VERSION_NUMBER);
        pmt->pmt_version_update = this_pmt_version != pmt_version_number;
        pmt_version_number = this_pmt_version;

        pmt->end_of_section = program_map_section +
            PMT_USHORT(program_map_section, SECTION_LENGTH) - SIZEOF_CRC_32;

        pmt->program_info_length = PMT_USHORT(program_map_section, PROGRAM_INFO_LENGTH);

        pmt->CA_system_ID = ca_id;
        start_of_outer_descriptors = program_map_section + OUTER_DESCRIPTORS_PMT_BYTE_OFFSET;
        pmt->first_es_info_loop = start_of_outer_descriptors + pmt->program_info_length;
        pmt->default_CA_descriptor = FindCaDescriptor((CA_DESCRIPTOR *)start_of_outer_descriptors,
            pmt->first_es_info_loop, ca_id);

        return program_map_section;
    }

    return NULL;
}
#endif
#endif /* CA_INTERFACE_VERSION_1_1 */

/*
void PMT_CloseAccess(PMT_ACCESS *pmt)
{
    CORE_UnlockPSITable(pmt->control);
    pmt->program_map_section = NULL;
}
*/

#if 0
CA_DESCRIPTOR *PMT_AccessCADescriptor(PMT_ACCESS *this, USHORT es_pid)
{
    USHORT elementary_PID;
    USHORT ES_info_length;
    CA_DESCRIPTOR *descriptor;

    /* reset ES_info ptr to first ES info loop */
    this->ES_info = (DVB_ES_INFO *)this->first_es_info_loop;

    while ((UBYTE *)this->ES_info < this->end_of_section) /* pointer comparison */
    {
        elementary_PID = TRIM_USHORT(this->ES_info->elementary_PID, BITS_IN_ELEMENTARY_PID);
        ES_info_length = TRIM_USHORT(this->ES_info->length, BITS_IN_ES_INFO_LENGTH);
        if (es_pid == elementary_PID)
        {
            descriptor = (CA_DESCRIPTOR *)this->ES_info->descriptors;

            if ((this->CA_descriptor = FindCaDescriptor(descriptor,
                (UBYTE *)descriptor + ES_info_length, this->CA_system_ID)) == NULL)
            {
                /* did not succeed to find specific CA descriptor for this PID */
                /* therefore, return default CA descriptor, if it exists, from outer descriptor loop */
                this->CA_descriptor = this->default_CA_descriptor;
            }
            break;
        }
        this->ES_info = (DVB_ES_INFO *)(this->ES_info->descriptors + ES_info_length);
    }
    return this->CA_descriptor;
}
#endif

#ifdef CI_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CheckNdsCaSystemId
 *  Description   : Checks if there is an NDS ca system id
 *
 *  Parameters    : const UBYTE *p_descriptor: Descriptor to find CAid in which
 *  Changes       : USHORT descriptors_length: Descriptor length
 *  Returns       : TRUE if there is an NDS ca ID FALSE otherwise.
 *
 ******************************************************************************/
BOOLEAN CheckNdsCaSystemId(const UBYTE *p_descriptor,
                            USHORT descriptors_length)
{
    BOOLEAN status=FALSE;
    CA_DESCRIPTOR *p_ca_descriptor;
    /*
     * WARNING:: other_CA_system_found retains value with which function is entered
     *           if no other CA system descriptor is found, set to TRUE otherwise.
     */
    while ((p_descriptor = FindDescriptor(p_descriptor, descriptors_length, DT_CA)) != NULL)
    {
        p_ca_descriptor = (CA_DESCRIPTOR *)p_descriptor;

        if (CheckNdsCaId(GET_USHORT(p_ca_descriptor->CA_system_ID)) == TRUE)
        {
            status = TRUE;
            break;
        }

        p_descriptor += p_ca_descriptor->length + SIZEOF_DESCRIPTOR_HEADER;
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : CheckCamCaSystemId
 *  Description   : Checks if there is a ca system id that belong to the CAM
 *
 *  Parameters    : const UBYTE *p_descriptor: Descriptor to find CAid in which
 *  Changes       : USHORT descriptors_length: Descriptor length
 *  Returns       : TRUE if there is an NDS ca ID FALSE otherwise.
 *
 ******************************************************************************/
BOOLEAN CheckCamCaSystemId(const UBYTE *p_descriptor,
                            USHORT descriptors_length)
{
    BOOLEAN status=FALSE;
    CA_DESCRIPTOR *p_ca_descriptor;
    /*
     * WARNING:: other_CA_system_found retains value with which function is entered
     *           if no other CA system descriptor is found, set to TRUE otherwise.
     */
    while ((p_descriptor = FindDescriptor(p_descriptor, descriptors_length, DT_CA)) != NULL)
    {
        p_ca_descriptor = (CA_DESCRIPTOR *)p_descriptor;

        if (CheckCamCaId(GET_USHORT(p_ca_descriptor->CA_system_ID)) == TRUE)
        {
            status = TRUE;
            break;
        }

        p_descriptor += p_ca_descriptor->length + SIZEOF_DESCRIPTOR_HEADER;
    }

    return status;

}
#endif /*CI_SUPPORT*/

