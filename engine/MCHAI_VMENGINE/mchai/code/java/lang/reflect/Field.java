/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  java.lang.reflect									*
 *  File Name           :  Field.java                                     		*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to deal with field meta information	        *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */

package java.lang.reflect;

import com.nds.core.FeatureNotSupportedException;

/**
 * A <code>Field</code> provides information about, and dynamic access to, a
 * single field of a class or an interface.  The reflected field may
 * be a class (static) field or an instance field.
 */
public final class Field implements Member {
//[FEATURE_JAVA_REFLECTION_START]//
	private static final int CLASS_INITIALIZING = 7;

	private Class type;

	private Class clazz;

	private Field root;

	private String name;

	private int slot;

	private int modifiers;
//[FEATURE_JAVA_REFLECTION_END]//
	
	Field() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			this.clazz = null;
			this.name = null;
			this.type = null;
			this.modifiers = -1;
			this.slot = -1;
			this.root = this;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	Field(Class declaringClass, String name, Class type, int modifiers, int slot) {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			this.clazz = declaringClass;
			this.name = name;
			this.type = type;
			this.modifiers = modifiers;
			this.slot = slot;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	Field copy() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			Field res = new Field(clazz, name, type, modifiers, slot);
			res.root = this;
			return res;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns the <code>Class</code> object representing the class or
	 * interface that declares the field represented by this <code>Field</code>
	 * object.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Class getDeclaringClass() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			return clazz;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns the name of the field represented by this <code>Field</code>
	 * object.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public String getName() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			return name;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns the Java language modifiers for the field represented by this
	 * <code>Field</code> object, as an integer. The <code>Modifier</code>
	 * class should be used to decode the modifiers.
	 * 
	 * @see Modifier
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public int getModifiers() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			return modifiers;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns a <code>Class</code> object that identifies the declared type
	 * for the field represented by this <code>Field</code> object.
	 * 
	 * @return a <code>Class</code> object identifying the declared type of
	 *         the field represented by this object
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Class getType() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			return type;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Compares this <code>Field</code> against the specified object. Returns
	 * true if the objects are the same. Two <code>Field</code> objects are
	 * the same if they were declared by the same class and have the same name
	 * and type.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public boolean equals(Object obj) {
//[FEATURE_JAVA_REFLECTION_START]//
		if (obj != null && obj instanceof Field) {
			Field other = (Field) obj;
			return (getDeclaringClass() == other.getDeclaringClass())
					&& (getName() == other.getName())
					&& (getType() == other.getType());
		}
//[FEATURE_JAVA_REFLECTION_END]//
		return false;
	}

	/**
	 * Returns a hashcode for this <code>Field</code>. This is computed as
	 * the exclusive-or of the hashcodes for the underlying field's declaring
	 * class name and its name.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public int hashCode() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			return getDeclaringClass().getName().hashCode() ^ getName().hashCode();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns a string describing this <code>Field</code>. The format is the
	 * access modifiers for the field, if any, followed by the field type,
	 * followed by a space, followed by the fully-qualified name of the class
	 * declaring the field, followed by a period, followed by the name of the
	 * field. For example:
	 * 
	 * <pre>
	 *       protected Object[] elementData;
	 * </pre>
	 * 
	 * <p>
	 * The modifiers are placed in canonical order as specified by "The Java
	 * Language Specification". This is <tt>public</tt>, <tt>protected</tt>
	 * or <tt>private</tt> first, and then other modifiers in the following
	 * order: <tt>static</tt>, <tt>final</tt>, <tt>transient</tt>,
	 * <tt>volatile</tt>.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public String toString() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			int mod = getModifiers();
			return (((mod == 0) ? "" : (Modifier.toString(mod) + " "))
					+ getTypeName(getType()) + " "
					+ getTypeName(getDeclaringClass()) + "." + getName());
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns the value of the field represented by this <code>Field</code>,
	 * on the specified object. The value is automatically wrapped in an object
	 * if it has a primitive type.
	 * 
	 * <p>
	 * The underlying field's value is obtained as follows:
	 * 
	 * <p>
	 * If the underlying field is a static field, the <code>obj</code>
	 * argument is ignored; it may be null.
	 * 
	 * <p>
	 * Otherwise, the underlying field is an instance field. If the specified
	 * <code>obj</code> argument is null, the method throws a
	 * <code>NullPointerException.</code> If the specified object is not an
	 * instance of the class or interface declaring the underlying field, the
	 * method throws an <code>IllegalArgumentException</code>.
	 * 
	 * <p>
	 * Otherwise, the value is retrieved from the underlying instance or static
	 * field. If the field has a primitive type, the value is wrapped in an
	 * object before being returned, otherwise it is returned as is.
	 * 
	 * <p>
	 * If the field is hidden in the type of <code>obj</code>, the field's
	 * value is obtained according to the preceding rules.
	 * 
	 * @param obj
	 *            object from which the represented field's value is to be
	 *            extracted
	 * @return the value of the represented field in object <tt>obj</tt>;
	 *         primitive values are wrapped in an appropriate object before
	 *         being returned
	 * 
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof).
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Object get(Object obj) throws IllegalArgumentException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			Object[] oarr = { null };
			if (-1 == natGet(obj, oarr)) {
				throw new IllegalArgumentException();
			}
			return oarr[0];
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Gets the value of a static or instance <code>boolean</code> field.
	 * 
	 * @param obj
	 *            the object to extract the <code>boolean</code> value from
	 * @return the value of the <code>boolean</code> field
	 * 
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if the field value cannot be
	 *                converted to the type <code>boolean</code> by a widening
	 *                conversion.
	 * @see Field#get
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public boolean getBoolean(Object obj) throws IllegalArgumentException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			Object o = get(obj);
			if (o instanceof Boolean)
				return ((Boolean)o).booleanValue();
			else
				throw new IllegalArgumentException();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Gets the value of a static or instance <code>byte</code> field.
	 * 
	 * @param obj
	 *            the object to extract the <code>byte</code> value from
	 * @return the value of the <code>byte</code> field
	 * 
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if the field value cannot be
	 *                converted to the type <code>byte</code> by a widening
	 *                conversion.
	 * @see Field#get
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public byte getByte(Object obj) throws IllegalArgumentException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			Object o = get(obj);
			if (o instanceof Byte)
				return ((Byte)o).byteValue();
			else
				throw new IllegalArgumentException();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Gets the value of a static or instance field of type <code>char</code>
	 * or of another primitive type convertible to type <code>char</code> via
	 * a widening conversion.
	 * 
	 * @param obj
	 *            the object to extract the <code>char</code> value from
	 * @return the value of the field converted to type <code>char</code>
	 * 
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if the field value cannot be
	 *                converted to the type <code>char</code> by a widening
	 *                conversion.
	 * @see Field#get
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public char getChar(Object obj) throws IllegalArgumentException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			Object o = get(obj);
			if (o instanceof Character)
				return ((Character)o).charValue();
			else
				throw new IllegalArgumentException();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Gets the value of a static or instance field of type <code>short</code>
	 * or of another primitive type convertible to type <code>short</code> via
	 * a widening conversion.
	 * 
	 * @param obj
	 *            the object to extract the <code>short</code> value from
	 * @return the value of the field converted to type <code>short</code>
	 * 
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if the field value cannot be
	 *                converted to the type <code>short</code> by a widening
	 *                conversion.
	 * @see Field#get
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public short getShort(Object obj) throws IllegalArgumentException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			Object o = get(obj);
			if (o instanceof Short)
				return ((Short)o).shortValue();
			else
				throw new IllegalArgumentException();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Gets the value of a static or instance field of type <code>int</code>
	 * or of another primitive type convertible to type <code>int</code> via a
	 * widening conversion.
	 * 
	 * @param obj
	 *            the object to extract the <code>int</code> value from
	 * @return the value of the field converted to type <code>int</code>
	 * 
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if the field value cannot be
	 *                converted to the type <code>int</code> by a widening
	 *                conversion.
	 * @see Field#get
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public int getInt(Object obj) throws IllegalArgumentException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			Object o = get(obj);
			if (o instanceof Integer)
				return ((Integer)o).intValue();
			else
				throw new IllegalArgumentException();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Gets the value of a static or instance field of type <code>long</code>
	 * or of another primitive type convertible to type <code>long</code> via
	 * a widening conversion.
	 * 
	 * @param obj
	 *            the object to extract the <code>long</code> value from
	 * @return the value of the field converted to type <code>long</code>
	 * 
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if the field value cannot be
	 *                converted to the type <code>long</code> by a widening
	 *                conversion.
	 * @see Field#get
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public long getLong(Object obj) throws IllegalArgumentException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			Object o = get(obj);
			if (o instanceof Long)
				return ((Long)o).longValue();
			else
				throw new IllegalArgumentException();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Sets the field represented by this <code>Field</code> object on the
	 * specified object argument to the specified new value. The new value is
	 * automatically unwrapped if the underlying field has a primitive type.
	 * 
	 * <p>
	 * The operation proceeds as follows:
	 * 
	 * <p>
	 * If the underlying field is static, the <code>obj</code> argument is
	 * ignored; it may be null.
	 * 
	 * <p>
	 * Otherwise the underlying field is an instance field. If the specified
	 * object argument is null, the method throws a
	 * <code>NullPointerException</code>. If the specified object argument is
	 * not an instance of the class or interface declaring the underlying field,
	 * the method throws an <code>IllegalArgumentException</code>.
	 * 
	 * <p>
	 * If the underlying field is of a primitive type, an unwrapping conversion
	 * is attempted to convert the new value to a value of a primitive type. If
	 * this attempt fails, the method throws an
	 * <code>IllegalArgumentException</code>.
	 * 
	 * <p>
	 * If, after possible unwrapping, the new value cannot be converted to the
	 * type of the underlying field by an identity or widening conversion, the
	 * method throws an <code>IllegalArgumentException</code>.
	 * 
	 * <p>
	 * If the underlying field is static, the class that declared the field is
	 * initialized if it has not already been initialized.
	 * 
	 * <p>
	 * The field is set to the possibly unwrapped and widened new value.
	 * 
	 * <p>
	 * If the field is hidden in the type of <code>obj</code>, the field's
	 * value is set according to the preceding rules.
	 * 
	 * @param obj
	 *            the object whose field should be modified
	 * @param value
	 *            the new value for the field of <code>obj</code> being
	 *            modified
	 * 
	 * @exception IllegalAccessException
	 *				  If fields are not accessible (e.g. final).
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if an unwrapping conversion
	 *                fails.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public void set(Object obj, Object value) throws IllegalArgumentException, IllegalAccessException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			if (Modifier.isFinal(modifiers)) {
				throw new IllegalAccessException ("Final can't be modified");
			}
			if (natSet(obj, value) == -1) {
				throw new IllegalArgumentException();
			}
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Sets the value of a field as a <code>boolean</code> on the specified
	 * object. This method is equivalent to <code>set(obj, zObj)</code>,
	 * where <code>zObj</code> is a <code>Boolean</code> object and
	 * <code>zObj.booleanValue() == z</code>.
	 * 
	 * @param obj
	 *            the object whose field should be modified
	 * @param z
	 *            the new value for the field of <code>obj</code> being
	 *            modified
	 * @exception IllegalAccessException
	 *				  If fields are not accessible (e.g. final).
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if an unwrapping conversion
	 *                fails.
	 * @see Field#set
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public void setBoolean(Object obj, boolean z)
			throws IllegalArgumentException, IllegalAccessException  {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			set(obj, new Boolean(z));
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Sets the value of a field as a <code>byte</code> on the specified
	 * object. This method is equivalent to <code>set(obj, bObj)</code>,
	 * where <code>bObj</code> is a <code>Byte</code> object and
	 * <code>bObj.byteValue() == b</code>.
	 * 
	 * @param obj
	 *            the object whose field should be modified
	 * @param b
	 *            the new value for the field of <code>obj</code> being
	 *            modified
	 * @exception IllegalAccessException
	 *				  If fields are not accessible (e.g. final).
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if an unwrapping conversion
	 *                fails.
	 * @see Field#set
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public void setByte(Object obj, byte b) throws IllegalArgumentException, IllegalAccessException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			set(obj, new Byte(b));
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Sets the value of a field as a <code>char</code> on the specified
	 * object. This method is equivalent to <code>set(obj, cObj)</code>,
	 * where <code>cObj</code> is a <code>Character</code> object and
	 * <code>cObj.charValue() == c</code>.
	 * 
	 * @param obj
	 *            the object whose field should be modified
	 * @param c
	 *            the new value for the field of <code>obj</code> being
	 *            modified
	 * @exception IllegalAccessException
	 *				  If fields are not accessible (e.g. final).
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if an unwrapping conversion
	 *                fails.
	 * @see Field#set
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public void setChar(Object obj, char c) throws IllegalArgumentException, IllegalAccessException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			set(obj, new Character(c));
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Sets the value of a field as a <code>short</code> on the specified
	 * object. This method is equivalent to <code>set(obj, sObj)</code>,
	 * where <code>sObj</code> is a <code>Short</code> object and
	 * <code>sObj.shortValue() == s</code>.
	 * 
	 * @param obj
	 *            the object whose field should be modified
	 * @param s
	 *            the new value for the field of <code>obj</code> being
	 *            modified
	 * @exception IllegalAccessException
	 *				  If fields are not accessible (e.g. final).
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if an unwrapping conversion
	 *                fails.
	 * @see Field#set
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public void setShort(Object obj, short s) throws IllegalArgumentException, IllegalAccessException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			set(obj, new Short(s));
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Sets the value of a field as an <code>int</code> on the specified
	 * object. This method is equivalent to <code>set(obj, iObj)</code>,
	 * where <code>iObj</code> is a <code>Integer</code> object and
	 * <code>iObj.intValue() == i</code>.
	 * 
	 * @param obj
	 *            the object whose field should be modified
	 * @param i
	 *            the new value for the field of <code>obj</code> being
	 *            modified
	 * @exception IllegalAccessException
	 *				  If fields are not accessible (e.g. final).
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if an unwrapping conversion
	 *                fails.
	 * @see Field#set
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public void setInt(Object obj, int i) throws IllegalArgumentException, IllegalAccessException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			set(obj, new Integer(i));
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Sets the value of a field as a <code>long</code> on the specified
	 * object. This method is equivalent to <code>set(obj, lObj)</code>,
	 * where <code>lObj</code> is a <code>Long</code> object and
	 * <code>lObj.longValue() == l</code>.
	 * 
	 * @param obj
	 *            the object whose field should be modified
	 * @param l
	 *            the new value for the field of <code>obj</code> being
	 *            modified
	 * @exception IllegalAccessException
	 *				  If fields are not accessible (e.g. final).
	 * @exception IllegalArgumentException
	 *                if the specified object is not an instance of the class or
	 *                interface declaring the underlying field (or a subclass or
	 *                implementor thereof), or if an unwrapping conversion
	 *                fails.
	 * @see Field#set
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public void setLong(Object obj, long l) throws IllegalArgumentException, IllegalAccessException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true){
			set(obj, new Long(l));
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}
	
//[FEATURE_JAVA_REFLECTION_START]//
	/*
	 * Utility routine to paper over array type names
	 */
	static String getTypeName(Class type) {
		if (type.isArray()) {
			try {
				Class cl = type;
				int dimensions = 0;
				while (cl.isArray()) {
					dimensions++;
					cl = cl.getComponentType();
				}
				StringBuffer sb = new StringBuffer();
				sb.append(cl.getName());
				for (int i = 0; i < dimensions; i++) {
					sb.append("[]");
				}
				return sb.toString();
			} catch (Throwable e) { /* FALLTHRU */
			}
		}
		return type.getName();
	}
	
	private native int natSet(Object obj, Object value);

	private native int natGet(Object obj, Object[] objar);
//[FEATURE_JAVA_REFLECTION_END]//
}
