/***************************************************************************
 *   Copyright (C) 2007 by Abhijeet Dev                                    *
 *   abhijeetd@nds.com                                                     *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU Library General Public License as       *
 *   published by the Free Software Foundation; either version 2 of the    *
 *   License, or (at your option) any later version.                       *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU Library General Public     *
 *   License along with this program; if not, write to the                 *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/
 /*CQ=>ULive00641537 Changes to support -finstrument-functions - 1.41 */

#ifndef _LINKLIST_H_
#define _LINKLIST_H_

#ifndef false
#define false (0)
#endif
#ifndef true
#define true (!false)
#endif
typedef int8_t bool;

typedef struct __D_TraceLink {
     int         magic;

     struct __D_TraceLink *next;
     struct __D_TraceLink *prev; /* The 'prev' pointer of the first element always points
                          to the last element of the list, for fast appending ;-) */
} TraceLink;

/******************************************************************************
 * Function:      trace_list_prepend()
 * Inputs:         
 * Ouputs:        None
 * Returns:       None
 * Description:  
 ******************************************************************************/ 
static __inline__ void trace_list_prepend( TraceLink **list, TraceLink *link )
{
     TraceLink *first = *list;

     link->next = first;

     if (first) {
          link->prev = first->prev;

          first->prev = link;
     }
     else
          link->prev = link;

     *list = link;
}

/******************************************************************************
 * Function:      trace_list_append()
 * Inputs:         
 * Ouputs:        None
 * Returns:       None
 * Description:  
 ******************************************************************************/ 
static __inline__ void trace_list_append( TraceLink **list, TraceLink *link )
{
     TraceLink *first = *list;

     link->next = NULL;

     if (first) {
          TraceLink *last = first->prev;

          link->prev = last;

          last->next = first->prev = link;
     }
     else
          *list = link->prev = link;
}


/******************************************************************************
 * Function:      trace_list_contains_element_EXPENSIVE()
 * Inputs:         
 * Ouputs:        None
 * Returns:       None
 * Description:  
 ******************************************************************************/ 
static __inline__ bool
trace_list_contains_element_EXPENSIVE( TraceLink *list, TraceLink *link )
{
    
     if (!link->prev && !link->next)
          return false;

     while (list) {
          if (list == link)
               return true;

          list = list->next;
     }

     return false;
}

/******************************************************************************
 * Function:      trace_list_count_elements_EXPENSIVE()
 * Inputs:         
 * Ouputs:        None
 * Returns:       None
 * Description:  
 ******************************************************************************/ 
static __inline__ int
trace_list_count_elements_EXPENSIVE( TraceLink *list )
{
     int count = 0;

     while (list) {
          
          count++;
          
          list = list->next;
     }

     return count;
}

/******************************************************************************
 * Function:      trace_list_remove()
 * Inputs:         
 * Ouputs:        None
 * Returns:       None
 * Description:  
 ******************************************************************************/ 
static __inline__ void
trace_list_remove( TraceLink **list, TraceLink *link )
{
     TraceLink *next;
     TraceLink *prev;

     next = link->next;
     prev = link->prev;

     if (next) {
	next->prev = prev;
	}
     else {
	 (*list)->prev = prev;
     }

     if (link == *list)
          *list = next;
     else {
          
          prev->next = next;
     }

     link->next = link->prev = NULL;

}

/******************************************************************************
 * Function:      trace_list_move_to_front()
 * Inputs:         
 * Ouputs:        None
 * Returns:       None
 * Description:  
 ******************************************************************************/ 
static __inline__ void
trace_list_move_to_front( TraceLink **list, TraceLink *link )
{
     TraceLink *next;
     TraceLink *prev;
     TraceLink *first;
     
     first = *list;

     if (first == link)
          return;

     next = link->next;
     prev = link->prev;

     if (next) {
          next->prev = prev;

          link->prev = first->prev;
     }
     else
          link->prev = prev;

     prev->next = next;

     link->next = first;

     first->prev = link;

     *list = link;
}

/******************************************************************************
 * Function:      trace_list_check_link()
 * Inputs:         
 * Ouputs:        None
 * Returns:       None
 * Description:  
 ******************************************************************************/ 
static __inline__ bool
trace_list_check_link( const TraceLink *link )
{
     return link != NULL;
}


#define trace_list_foreach(elem, list)                     \
     for (elem = (__typeof__(elem))(list);                      \
          trace_list_check_link( (TraceLink*)(elem) );    \
          elem = (__typeof__(elem))(((TraceLink*)(elem))->next))

#define trace_list_foreach_safe(elem, temp, list)                                             \
     for (elem = (__typeof__(elem))(list), temp = ((__typeof__(temp))(elem) ? (__typeof__(temp))(((TraceLink*)(elem))->next) : NULL); \
          trace_list_check_link( (TraceLink*)(elem) );                                       \
          elem = (__typeof__(elem))(temp), temp = ((__typeof__(temp))(elem) ? (__typeof__(temp))(((TraceLink*)(elem))->next) : NULL))


#endif

