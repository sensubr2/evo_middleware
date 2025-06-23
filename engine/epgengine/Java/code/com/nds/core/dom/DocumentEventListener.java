/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  Document Event Interface
*  File Name           :  DocumentEventListener.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   gibsonw  $$Date:   Apr 05 2004 14:03:28  $
*
******************************************************************************/

package com.nds.core.dom;
//[FEATURE_BDOM_START]//

/**
 * Handles events relating to a particular DOM Document object.
 */
public
interface DocumentEventListener
{
    /**
     * <p>
     * Signals a DOM Out Of Memory event to the interactive application.
     * </p>
     *
     * <p>
     * This method is invoked when the bDOM Engine experiences a shortage of
     * memory required to complete an operation. This will generally be caused
     * by too many references to objects whose underlying data span multiple
     * data modules i.e. if not all data modules can be loaded into memory at
     * once. Typically an application will destroy a number of active DOM
     * objects to free up memory.
     * </p>
     *
     * @param   d   DOM Document object that this event relates to.
     */
	public void DomDocumentOutOfMemory( Document d );

    /**
     * <p>
     * Signals a DOM Data Ready event to the interactive application.
     * </p>
     *
     * <p>
     * This method is invoked when the loading of data to satisfy a number of
     * object requests has completed. This method is also invoked after the
     * index module has been successfully loaded with
     * {@link com.nds.core.dom.Document#load} or using
     * {@link com.nds.core.dom.Document#Document(String name)}.
     * </p>
     *
     * <p>
     * Any requests for objects whose underlying data is already loaded
     * will not cause this method to be invoked.
     * </p>
     *
     * <p>
     * The bDOM Engine will signal a single data ready event once all pending
     * requests for data have been satisfied. If multiple object requests,
     * that trigger the loading of multiple data modules, have been issued
     * then this handler could be executed just once depending on whether any
     * required data modules are not currently cached within the STB. This
     * issue is discussed in the following example.
     * </p>
     *
     * <p><i>Example:</i></p>
     *
     * <p>
     * This example shows how the ondataready handler should be used to handle
     * the loading of an index module and a number of data modules.
     * </p>
     *
     * <p>Consider the following XML data describing a football league:</p>
     *
     * <p>
     * <pre>
     * &lt;LEAGUE ID="L001"&gt;
     *     &lt;TEAM ID="T001"&gt;
     *         &lt;PLAYER ID="P001" .../&gt;
     *         &lt;PLAYER ID="P002" .../&gt;
     *         ...
     *     &lt;/TEAM&gt;
     *     &lt;TEAM ID="T002"&gt;
     *         &lt;PLAYER ID="P012" .../&gt;
     *     &lt;/TEAM&gt;
     *      ...
     * &lt;/LEAGUE&gt;
     * </pre>
     * </p>
     *
     * <p>
     * This data could be partitioned across multiple data modules so that
     * information for each football team is stored in a separate data module.
     * </p>
     *
     * <p>
     * <pre>
     *                   ----------------
     *                   |    League    |
     *                   ----------------
     *                           |
     *         -------------------------------------
     *         |                 |                 |
     * ----------------  ----------------  ----------------
     * |Team ID="T001"|  |Team ID="T002"|  |Team ID="...."|
     * ----------------  ----------------  ----------------
     * </pre>
     * </p>
     *
     * <p>
     * The data modules that contain information for team IDs "T001" and
     * "T002" could be loaded using the DomDocumentDataReady method as
     * follows:
     * </p>
     *
     * <p>
     * <pre>
     * private int dataReadyCount = 0;
     * private Document myDocument = new Document(this);
     * private Node team1;
     * private Node team2;
     * 
     * public void start()
     * {
     *     try
     *     {
     *         myDocument.load("dsmcc://00000003/data.dom");
     *     }
     *     catch(DOMException e)
     *     {
     *     }
     * }
     * 
     * public void DomDocumentDataReady(Document d)
     * {
     *     try
     *     {
     *         switch(++dataReadyCount)
     *         {
     *             // Index module loaded
     *             case 1:
     * 
     *                 // Issue request to load data module for TEAM ID="T001"
     *                 team1 = myDocument.getElementById("T001");
     *                 break;
     * 
     *             // Data module for TEAM ID="T001" now loaded
     *             case 2:            
     * 
     *                 team1 = myDocument.getElementById("T001");
     * 
     *                 // Issue request to load data module for TEAM ID="T002"
     *                 team2 = myDocument.getElementById("T002");
     *                 break;
     * 
     *             // Data module for TEAM ID="T002" now loaded
     *             case 3:
     * 
     *                 team2 = myDocument.getElementById("T002");
     *                 break;
     * 
     *             default:
     *                 break;
     *         }
     *     }
     *     catch (DOMException e)
     *     {
     *     }
     * }
     * </pre>
     * </p>
     *
     * <p>
     * Care should be taken when issuing multiple requests for objects whose
     * underlying data exist in different data modules. It is important that
     * all code for handling such requests is authored to ensure that a
     * maximum of 1 data module is pending before the next invocation of the
     * DomDocumentDataReady method occurs. Issuing a number of requests that
     * trigger the loading of multiple data modules at any one time would
     * cause unpredictable behaviour within a STB environment.
     * </p>
     *
     * <p>
     * The following example shows how NOT to author the DomDocumentDataReady
     * method from the previous example:
     * </p>
     *
     * <p>
     * <pre>
     * private int dataReadyCount = 0;
     * private Document myDocument = new Document(this);
     * private Node team1;
     * private Node team2;
     * 
     * public void start()
     * {
     *     try
     *     {
     *         myDocument.load("dsmcc://00000003/data.dom");
     *     }
     *     catch(DOMException e)
     *     {
     *     }
     * }
     * 
     * public void DomDocumentDataReady(Document d)
     * {
     *     try
     *     {
     *         switch(++dataReadyCount)
     *         {
     *             // Index module loaded
     *             case 1:
     * 
     *                 // Issue request to load data module for TEAM ID="T001"
     *                 team1 = myDocument.getElementById("T001");
     *
     *                 // Issue request to load data module for TEAM ID="T002"
     *                 team2 = myDocument.getElementById("T002");
     *                 break;
     * 
     *             case 2:            
     * 
     *                 team1 = myDocument.getElementById("T001");
     *                 team2 = myDocument.getElementById("T002");
     *                 break;
     * 
     *             default:
     *                 break;
     *         }
     *     }
     *     catch (DOMException e)
     *     {
     *     }
     * }
     * </pre>
     * </p>
     *
     * <p>
     * In this example, a total of 2 objects are requested after the index
     * module has loaded. As the data required to satisfy these requests exist
     * in separate data modules, the bDOM Engine will need to load a total of
     * 2 data modules.
     * </p>
     *
     * <p>
     * If the data module for the first request is currently cached within the
     * STB then the bDOM Engine could signal a data ready event just before
     * the second object request is issued. The bDOM Engine will then signal
     * another data ready event when the second data module is acquired. This
     * would cause the DomDocumentDataReady method to be invoked a total of 3
     * times (including the first time for the index module).
     * </p>
     *
     * <p>
     * However, if the data modules for both object requests are currently not
     * cached then the bDOM Engine will just signal a single data ready event
     * when both data modules have been acquired. This is because the bDOM
     * Engine will not have loaded the first data module before the request
     * for data from the second data module has been issued. This would cause
     * the DomDocumentDataReady method to be invoked just 2 times.
     * </p>
     *
     * <p>
     * Application developers need to be able to guarantee exactly how many
     * times the DomDocumentDataReady method will be invoked to ensure correct
     * behaviour of their application. Therefore it is very important that
     * their application is only ever waiting for a maximum of one data module
     * to be loaded by the bDOM engine before the next invocation of the
     * DomDocumentDataReady method.
     * </p>
     *
     * @param   d   DOM Document object that the event relates to.
     */
	public void DomDocumentDataReady( Document d );

    /**
     * <p>
     * Signals a DOM Data Not Found event to the interactive application.
     * </p>
     *
     * <p>
     * This method is invoked if the specified index module could not be
     * loaded from the location specified. This may occur after using either
     * {@link com.nds.core.dom.Document#load} or
     * {@link com.nds.core.dom.Document#Document(String name)}.
     * </p>
     *
     * @param   d   DOM Document object that the event relates to.
     */
	public void DomDocumentDataNotFound( Document d );

    /**
     * <p>
     * Signals a DOM Structure Changed event to the interactive application.
     * </p>
     *
     * <p>
     * This method is invoked if the structure of Nodes within the Document
     * tree have changed. Any existing references to DOM objects may now be
     * invalid. Typically an application will re-request all active DOM
     * objects. This will ensure that all object references remain valid.
     * </p>
     *
     * @param   d   DOM Document object that the event relates to.
     */
	public void DomDocumentStructureChanged( Document d );

    /**
     * <p>
     * Signals a DOM Content Changed event to the interactive application.
     * </p>
     *
     * <p>
     * This method is invoked if the value of a number of Nodes within a
     * Document have changed but their structure within the Document tree
     * remains unchanged. Typically an application will poll all references to
     * Node objects currently in use when this method is invoked to determine
     * their updated values.
     * </p>
     *
     * @param   d   DOM Document object that the event relates to.
     */
	public void DomDocumentContentChanged( Document d );
}
//[FEATURE_BDOM_END]//