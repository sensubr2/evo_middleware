/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  java.awt.Toolkit object implementation
*  File Name           :  Color.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   gibsonw  $$Date:   Sep 11 2003 10:44:16  $
*
******************************************************************************/

package java.awt;

import java.net.URL;
import java.awt.image.ImageObserver;

/**
 * <p>
 * This class is the abstract superclass of all actual implementations of the Abstract
 * Window Toolkit. Subclasses of Toolkit are used to bind the various components to
 * particular native toolkit implementations.
 * </p>
 *
 * <h3>Interfaces not implemented</h3>
 *
 * <p> none </p>
 *
 * <h3>SuperClasses not implemented</h3>
 *
 * <p> none </p>
 *
 * <h3>Local Methods not implemented</h3>
 *
 * <li><code>  java.awt.peer.ButtonPeer createButton(Button target)  </code></li>
 * <li><code>  java.awt.peer.TextFieldPeer createTextField(TextField target)  </code></li>
 * <li><code>  java.awt.peer.LabelPeer createLabel(Label target)  </code></li>
 * <li><code>  java.awt.peer.ListPeer createList(List target)  </code></li>
 * <li><code>  java.awt.peer.CheckboxPeer createCheckbox(Checkbox target)  </code></li>
 * <li><code>  java.awt.peer.ScrollbarPeer createScrollbar(Scrollbar target)  </code></li>
 * <li><code>  java.awt.peer.ScrollPanePeer createScrollPane(ScrollPane target)  </code></li>
 * <li><code>  java.awt.peer.TextAreaPeer createTextArea(TextArea target)  </code></li>
 * <li><code>  java.awt.peer.ChoicePeer createChoice(Choice target)  </code></li>
 * <li><code>  java.awt.peer.FramePeer createFrame(Frame target)  </code></li>
 * <li><code>  java.awt.peer.CanvasPeer createCanvas(Canvas target)  </code></li>
 * <li><code>  java.awt.peer.PanelPeer createPanel(Panel target)  </code></li>
 * <li><code>  java.awt.peer.WindowPeer createWindow(Window target)  </code></li>
 * <li><code>  java.awt.peer.DialogPeer createDialog(Dialog target)  </code></li>
 * <li><code>  java.awt.peer.MenuBarPeer createMenuBar(MenuBar target)  </code></li>
 * <li><code>  java.awt.peer.MenuPeer createMenu(Menu target)  </code></li>
 * <li><code>  java.awt.peer.PopupMenuPeer createPopupMenu(PopupMenu target)  </code></li>
 * <li><code>  java.awt.peer.MenuItemPeer createMenuItem(MenuItem target)  </code></li>
 * <li><code>  java.awt.peer.FileDialogPeer createFileDialog(FileDialog target) </code></li>
 * <li><code>  java.awt.peer.CheckboxMenuItemPeer createCheckboxMenuItem(CheckboxMenuItem target)  </code></li>
 * <li><code>  java.awt.peer.LightweightPeer createComponent(Component target)  </code></li>
 * <li><code>  java.awt.peer.FontPeer getFontPeer(String name,int style)  </code></li>
 * <li><code>  void loadSystemColors(int[] systemColors)  </code></li>
 * <li><code>  void setDynamicLayout(boolean dynamic)  </code></li>
 * <li><code>  boolean isDynamicLayoutSet()  </code></li>
 * <li><code>  boolean isDynamicLayoutActive()  </code></li>
 * <li><code>  Insets getScreenInsets(GraphicsConfiguration gc)   </code></li>
 * <li><code>  ColorModel getColorModel()  </code></li>
 * <li><code>  String[] getFontList()                                    </code></li>
 * <li><code>  FontMetrics getFontMetrics(Font font)  </code></li>
 * <li><code>  Image createImage(ImageProducer producer)  </code></li>
 * <li><code>  PrintJob getPrintJob(Frame frame,String jobtitle,Properties props)  </code></li>
 * <li><code>  PrintJob getPrintJob(Frame frame,String jobtitle,JobAttributes jobAttributes,PageAttributes pageAttributes)  </code></li>
 * <li><code>  Clipboard getSystemClipboard()  </code></li>
 * <li><code>  Clipboard getSystemSelection()  </code></li>
 * <li><code>  int getMenuShortcutKeyMask()  </code></li>
 * <li><code>  boolean getLockingKeyState(int keyCode)  </code></li>
 * <li><code>  void setLockingKeyState(int keyCode,boolean on)  </code></li>
 * <li><code>  static Container getNativeContainer(Component c)  </code></li>
 * <li><code>  Cursor createCustomCursor(Image cursor,Point hotSpot,String name)  </code></li>
 * <li><code>  Dimension getBestCursorSize(int preferredWidth,int preferredHeight)  </code></li>
 * <li><code>  int getMaximumCursorColors()  </code></li>
 * <li><code>  boolean isFrameStateSupported(int state)  </code></li>
 * <li><code>  EventQueue getSystemEventQueue()  </code></li>
 * <li><code>  EventQueue getSystemEventQueueImpl()                                       </code></li>
 * <li><code>  java.awt.dnd.peer.DragSourceContextPeer createDragSourceContextPeer(DragGestureEvent dge)  </code></li>
 * <li><code>  DragGestureRecognizer createDragGestureRecognizer(Class abstractRecognizerClass,DragSource ds,Component c,int srcActions,DragGestureListener dgl)                                                                               </code></li>
 * <li><code>  Object getDesktopProperty(String propertyName)  </code></li>
 * <li><code>  void setDesktopProperty(String name,Object newValue)  </code></li>
 * <li><code>  Object lazilyLoadDesktopProperty(String name)  </code></li>
 * <li><code>  void initializeDesktopProperties()  </code></li>
 * <li><code>  void addPropertyChangeListener(String name,PropertyChangeListener pcl)  </code></li>
 * <li><code>  void removePropertyChangeListener(String name,PropertyChangeListener pcl)  </code></li>
 * <li><code>  PropertyChangeListener[] getPropertyChangeListeners()  </code></li>
 * <li><code>  PropertyChangeListener[] getPropertyChangeListeners(String propertyName)  </code></li>
 * <li><code>  void addAWTEventListener(AWTEventListener listener,long eventMask)  </code></li>
 * <li><code>  void removeAWTEventListener(AWTEventListener listener)  </code></li>
 * <li><code>  AWTEventListener[] getAWTEventListeners()  </code></li>
 * <li><code>  AWTEventListener[] getAWTEventListeners(long eventMask)  </code></li>
 * <li><code>  Map mapInputMethodHighlight(InputMethodHighlight highlight)  </code></li>
 * <li><code>  Image getImage(String filename); </code></li>
 * <li><code>  Image getImage(URL url); </code></li>
 * <li><code>  Image createImage(String filename); </code></li>
 * <li><code>  Image createImage(URL url); </code></li>
 * <li><code>  boolean prepareImage(Image image,int width,int height,ImageObserver observer); </code></li>
 *
 * <h3>Local Fields not implemented</h3>
 *
 * <li><code> protected final Map desktopProperties </code></li>
 * <li><code> protected final PropertyChangeSupport desktopPropsSupport </code></li>
 *
 * <h3>NDS Specific Methods Added</h3>
 *
 * <p> none </p>
 *
 * <h3>Other differences to AWT</h3>
 *
 * <p>This implementation does not currently support properties. Any property request
 * will return the given default value.</p>
 */

public abstract
class Toolkit
{
    /* Constants representing different OSD resolutions; the values are as defined by Core- apihdtv.h */
    /**
     * Standard Definition(SD) display resolution
     */
    public final static int RESOLUTION_SD           = 5;

    /**
     * High Definition(HD) display resolution
     */
    public final static int RESOLUTION_HD_1280X720  = 6;
    public final static int RESOLUTION_HD_1920X1080  = 7;

    /**
     * Query failed to get the current display resolution
     */
    public final static int RESOLUTION_ERROR        = -1;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Standard Definition(SD) display resolution in NTSC format
     */
    public final static int RESOLUTION_SD_NTSC      = 0x01;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    /**
     * Standard Definition(SD) display resolution in PAL format
     */
    public final static int RESOLUTION_SD_PAL       = 0x02;

    /**
     * High Definition(HD) display resolution in 1280*720p format
     */
    public final static int RESOLUTION_HD_720p      = 0x03;

    /**
     * High Definition(HD) display resolution in 1920*1080i format
     */
    public final static int RESOLUTION_HD_1080i     = 0x04;

	public
	Toolkit()
	{
	}

    /**
     * Gets the default toolkit. Application should use ToolKit.getInstance()
     * to invoke/use any members on object returned by this API.
     *
     * @return
     *         the instance of the ToolKit object.
	 */
	public static
	Toolkit getDefaultToolkit()
	{
		return new com.nds.core.awt.NDSToolkit();
	}

    /**
     * Gets the size of the screen.
     * @return    the size of this toolkit's screen, in pixels.
     */
	public abstract Dimension getScreenSize() throws HeadlessException;

    /**
     * Sets the OSD input resolution.
     *
     * The OSD resolution configuration is applicable only in STB platforms that support HD.
     * Refer to RESOLUTION_* constants for valid values.
     *
     * @param inputResln     The resolution to be set.
     *
     * @return                  <code>boolean</code> True if the setting was successful, otherwise returns False.
     */
	public abstract boolean setInputResolution(int inputResln);

    /**
     * Returns the screen resolution in dots-per-inch.
     * @return    this toolkit's screen resolution, in dots-per-inch.
     */
    public abstract int getScreenResolution();

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Synchronizes this toolkit's graphics state. Some window systems
     * may do buffering of graphics events.
     * <p>
     * This method ensures that the display is up-to-date. It is useful
     * for animation.
     */
    public abstract void sync();
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    /**
     * Indicates the construction status of a specified image that is
     * being prepared for display.
     * <p>
     * If the values of the width and height arguments are both
     * <code>-1</code>, this method returns the construction status of
     * a screen representation of the specified image in this toolkit.
     * Otherwise, this method returns the construction status of a
     * scaled representation of the image at the specified width
     * and height.
     * <p>
     * This method does not cause the image to begin loading.
     * An application must call <code>prepareImage</code> to force
     * the loading of an image.
     * <p>
     * This method is called by the component's <code>checkImage</code>
     * methods.
     * <p>
     * Information on the flags returned by this method can be found
     * with the definition of the <code>ImageObserver</code> interface.
     * @param     image   the image whose status is being checked.
     * @param     width   the width of the scaled version whose status is
     *                 being checked, or <code>-1</code>.
     * @param     height  the height of the scaled version whose status
     *                 is being checked, or <code>-1</code>.
     * @param     observer   the <code>ImageObserver</code> object to be
     *                 notified as the image is being prepared.
     * @return    the bitwise inclusive <strong>OR</strong> of the
     *                 <code>ImageObserver</code> flags for the
     *                 image data that is currently available.
	 */
	public abstract int checkImage(Image image,int width,int height,ImageObserver observer);

    /**
     * Creates an image which decodes the image stored in the specified
     * byte array. Currently this supports PNG, BMP and DIB images.
     * <p> For Fusion: BMP is not supported.
     * @param     imagedata   an array of bytes, representing
     *                         image data in a supported image format.
     * @return    an image.
     */
	public Image createImage(byte[] imagedata)
	{
		return createImage( imagedata, 0, imagedata.length );
	}

    /**
     * Creates an image which decodes the image stored in the specified
     * byte array, and at the specified offset and length. Currently this
     * supports PNG, BMP and DIB images.
     * <p> For Fusion: BMP is not supported.
     * @param     imagedata   an array of bytes, representing
     *                         image data in a supported image format.
     * @param     imageoffset  the offset of the beginning
     *                         of the data in the array.
     * @param     imagelength  the length of the data in the array.
     * @return    an image.
     */
	public abstract Image createImage(byte[] imagedata,int imageoffset,int imagelength);

    /**
     * Emits an audio beep.
     */
	public abstract void beep();

    /**
     * Gets a property with the specified key and default.
     * This method returns defaultValue if the property is not found.
     *
     * @return
     * default value of the key if not found.
     * value of the property if found.
     *
     */
	public static
	String getProperty(String key,String defaultValue)
	{
		return defaultValue;
	}
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Get the User Preference Display resolution.
     *
     * Used to query the user preferred resolution which is being used.
     *
     * @return            The following  formats are supported -
     *                          {@link Toolkit#RESOLUTION_SD_NTSC},
     *                          {@link Toolkit#RESOLUTION_SD_PAL},
     *                          {@link Toolkit#RESOLUTION_HD_720p},
     *                          {@link Toolkit#RESOLUTION_HD_1080i},
     *                          {@link Toolkit#RESOLUTION_ERROR},
     *
     */
    public abstract int getUserPrefDisplayResolution();
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}

