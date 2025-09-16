


#include "lrt_msm_sp.h"
#include "ms_sp.h"
#include "nds/xstd.h"
#include "xi64_conversion.h"

static LRT_MSM_SP_SPEED_NFY LrtSpeedNfy = NULL;
static LRT_MSM_SP_POSITION_NFY LrtPositionNfy = NULL;
static LRT_MSM_SP_FRAMES_ADVANCED_NFY LrtFramesAdvancedNfy = NULL;

void MsmSpSpeedListener(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_SP_NFY_REASON      nfy_reason,
    MSM_SP_STATUS          status,
    int32_t                speed);

void MsmSpPositionListener(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_SP_NFY_REASON      nfy_reason,
    MSM_SP_STATUS          status,
    xint64_t               position_in_milli);

void MsmSpFramesAdvancedListener(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_SP_STATUS          status);


static uint32_t		g_position_offset;

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_Init(void)
{
    return MS_SP_Init();
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_Term(void)
{
    return MS_SP_Term();
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_SetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection,
    uint32_t      is_forward,
    uint32_t       speed)
{
    int32_t signed_speed = (int32_t)speed;

    if (!is_forward)
	signed_speed *= -1;
    return MS_SP_SetSpeed(h_media_connection, signed_speed);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_GetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    return MS_SP_GetSpeed(h_media_connection);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_SetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection,
    LRT_MSM_SP_REF_POINT reference_point,
    uint32_t             is_positive,
    uint32_t             offset_in_milli)
{
    xint64_t offset64;
    xint64_t one;
    xint64_t zero;
    xint64_t minus_one;

    offset64 = i32_to_xint64_t(0, offset_in_milli);
    if (!is_positive)
    {
	one = i32_to_xint64_t(0, 1);
	zero = i32_to_xint64_t(0, 0);
	minus_one = xint64_t_sub(&zero, &one);
	offset64 = xint64_t_mult(&offset64, &minus_one);
    }

	printf("*** lrt_msm_sp set position=%d \n",
		   offset_in_milli);

    return MS_SP_SetPosition(h_media_connection, reference_point, offset64);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_GetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    return MS_SP_GetPosition(h_media_connection);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_AdvaceFrames(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t              num_frames)
{
    return MS_SP_AdvaceFrames(h_media_connection, num_frames);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_RegisterSpeedNfy(
    LRT_MSM_SP_SPEED_NFY lrt_speed_nfy)
{
    LrtSpeedNfy = lrt_speed_nfy;
    return MS_SP_RegisterSpeedListener(MsmSpSpeedListener);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_UnregisterSpeedNfy(
    LRT_MSM_SP_SPEED_NFY lrt_speed_nfy)
{
    return MS_SP_UnregisterSpeedListener(MsmSpSpeedListener);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_RegisterPositionNfy(
    LRT_MSM_SP_POSITION_NFY lrt_position_nfy)
{
    LrtPositionNfy = lrt_position_nfy;
    return MS_SP_RegisterPositionListener(MsmSpPositionListener);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_UnregisterPositionNfy(
    LRT_MSM_SP_POSITION_NFY lrt_position_nfy)
{
    return MS_SP_UnregisterPositionListener(MsmSpPositionListener);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_RegisterFramesAdvancedNfy(
    LRT_MSM_SP_FRAMES_ADVANCED_NFY lrt_frames_advanced_nfy)
{
    LrtFramesAdvancedNfy = lrt_frames_advanced_nfy;
    return MS_SP_RegisterFramesAdvancedListener(MsmSpFramesAdvancedListener);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_UnregisterFramesAdvancedNfy(
    LRT_MSM_SP_FRAMES_ADVANCED_NFY lrt_frames_advanced_nfy)
{
    return MS_SP_UnregisterFramesAdvancedListener(MsmSpFramesAdvancedListener);
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_PositionDiffSet(
    MCM_MEDIACONN_HANDLE h_media_connection,
    uint32_t             offset_in_milli)
{

	g_position_offset = offset_in_milli;

    return MSM_SP_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_PositionDiffCheck(
    MCM_MEDIACONN_HANDLE h_media_connection,
    uint32_t             offset_in_milli,
    uint32_t             expected_difference,
	uint32_t			 error_allowance)
{

	// if no error difference specified, assume +-5%
	if (error_allowance == 0)
		error_allowance = expected_difference / 10;

	if ((offset_in_milli - g_position_offset > expected_difference  + (error_allowance/2)) ||
		(offset_in_milli - g_position_offset < expected_difference - (error_allowance/2)))
	{
		printf("*** lrt_msm_sp position diff check. positions=%d %d, expected=%d actual=%d allowance=%d FAILED\n",
		   g_position_offset, 
		   offset_in_milli,
		   expected_difference,
		   offset_in_milli - g_position_offset,
		   error_allowance);
		return MSM_SP_STATUS_ERROR;
	}
	else
	{
		printf("*** lrt_msm_sp position diff check. positions=%d %d, expected=%d actual=%d allowance=%d PASSED\n",
		   g_position_offset, 
		   offset_in_milli,
		   expected_difference,
		   offset_in_milli - g_position_offset,
		   error_allowance);
	    return MSM_SP_STATUS_OK;
	}
}


void MsmSpSpeedListener(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_SP_NFY_REASON      nfy_reason,
    MSM_SP_STATUS          status,
    int32_t                speed)
{
    uint32_t is_positive;

    if (speed >= 0)
    {
	is_positive = 1;	
    }
    else
    {
	is_positive = 0;
	speed *= -1;
    }

    LrtSpeedNfy(h_media_connection, nfy_reason, status, is_positive, (uint32_t)speed);

    printf("*** lrt_msm_sp speed notification. status=%d is_positive=%d speed=%d\n",
	   status, 
	   is_positive,
	   speed);

}

void MsmSpPositionListener(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_SP_NFY_REASON      nfy_reason,
    MSM_SP_STATUS          status,
    xint64_t                 position_in_milli)
{
    XI64 pos_xi64;
    XLONG high;
    XULONG low;

    /* first convert to XI64 since xint64_t_to_i32 has a bug on 7401 */
    xint64_t_to_XI64(&position_in_milli, &pos_xi64);
    XI64GetLong(&pos_xi64, &high, &low);

    printf("*** lrt_msm_sp position notification. status=%d position_in_milli=%d\n",
	   status,
	   low);
    
    LrtPositionNfy(h_media_connection, nfy_reason, status, low);    
}

void MsmSpFramesAdvancedListener(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_SP_STATUS          status)
{
    printf("*** lrt_msm_sp frames advanced notification. status=%d\n",
	   status);
  
    LrtFramesAdvancedNfy(h_media_connection, status);
}
