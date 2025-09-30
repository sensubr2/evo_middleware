/* THIS IS A TEMPORARY FILE */
/* If included when milestones are defined, it will abort with an error */
/* If not, it allows components to still compile (and as a side effect, disables all milestone printing) */

#ifdef XDEBUG_MILESTONES
#error Milestones defined, but still using MIL_XTV_COMPONENT_IDS!
#else
/* I'd like to use this, but some compilers don't accept #warning */
/* #warning Using MIL_XTV_COMPONENT_IDS! */



#undef MIL_LOG_0
#undef MIL_LOG_1
#undef MIL_LOG_2
#undef MIL_LOG_3
#undef MIL_LOG_4
#undef MIL_LOG_5
#undef MIL_LOG_6
#undef MIL_LOG_7
#undef MIL_LOG_8


#define MIL_LOG_0(stat, mil_id)

#define MIL_LOG_1(stat, mil_id, p1)

#define MIL_LOG_2(stat, mil_id, p1, p2)

#define MIL_LOG_3(stat, mil_id, p1, p2, p3)

#define MIL_LOG_4(stat, mil_id, p1, p2, p3, p4)

#define MIL_LOG_5(stat, mil_id, p1, p2, p3, p4, p5)

#define MIL_LOG_6(stat, mil_id, p1, p2, p3, p4, p5, p6)

#define MIL_LOG_7(stat, mil_id, p1, p2, p3, p4, p5, p6, p7)

#define MIL_LOG_8(stat, mil_id, p1, p2, p3, p4, p5, p6, p7, p8)

#endif
