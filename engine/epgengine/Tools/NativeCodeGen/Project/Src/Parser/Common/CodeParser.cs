namespace NativeCodeGen.Src.Parser.Common
{
	using NativeCodeGen.Src.Parser;

	public class CodeParser 
	{
		public CodeParser()
		{
		}
		private int getIndex(int indexByte1, int indexByte2){return (indexByte1 << 8) | indexByte2;}
		public void parse(byte []code)
		{
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			int count = 0;
			int index = 0;
			while(index < code.Length)
			{
				int opcode = code[index] & 0xFF;
				Debug.printDebug("Opcode: " + opcode);
				switch(opcode)
				{
					case 0: // (0x00) nop
						break;
					case 1: // (0x01) aconst_null
						break;
					case 2: // (0x02) iconst_m1
						break;
					case 3: // (0x03) iconst_0
					case 4: // (0x04) iconst_1
					case 5: // (0x05) iconst_2
					case 6: // (0x06) iconst_3
					case 7: // (0x07) iconst_4
					case 8: // (0x08) iconst_5
						// Push the int constant <i> (-1, 0, 1, 2, 3, 4 or 5) onto the operand stack.
						Debug.printDebug("Pushing the int constant " + (opcode-3));
						break;
					case 9: // (0x09) lconst_0
					case 10: // (0x0a) lconst_1
						break;
					case 11: // (0x0b) fconst_0
					case 12: // (0x0c) fconst_1
					case 13: // (0x0d) fconst_2
						break;
					case 14: // (0x0e) dconst_0
					case 15: // (0x0f) dconst_1
						break;
					case 16: // (0x10) bipush
						// Push byte
						byte value = code[index++];
						Debug.printDebug("Pusing byte value " + value);
						break;
					case 17: // (0x11) sipush
						break;
					case 18: // (0x12) ldc
						break;
					case 19: // (0x13) ldc_w
						break;
					case 20: // (0x14) ldc2_w
						break;
					case 21: // (0x15) iload
						break;
					case 22: // (0x16) lload
						break;
					case 23: // (0x17) fload
						break;
					case 24: // (0x18) dload
						break;
					case 25: // (0x19) aload
						break;
					case 26: // (0x1a) iload_0
					case 27: // (0x1b) iload_1
					case 28: // (0x1c) iload_2
					case 29: // (0x1d) iload_3
						break;
					case 30: // (0x1e) lload_0
					case 31: // (0x1f) lload_1
					case 32: // (0x20) lload_2
					case 33: // (0x21) lload_3
						break;
					case 34: // (0x22) fload_0
					case 35: // (0x23) fload_1
					case 36: // (0x24) fload_2
					case 37: // (0x25) fload_3
						break;
					case 38: // (0x26) dload_0
					case 39: // (0x27) dload_1
					case 40: // (0x28) dload_2
					case 41: // (0x29) dload_3
						break;
					case 42: // (0x2a) aload_0
					case 43: // (0x2b) aload_1
					case 44: // (0x2c) aload_2
					case 45: // (0x2d) aload_3
						//methodInfo.attributes[]
						//classFile.methods[]
						//(opcode-42);
						break;
					case 46: // (0x2e) iaload
						break;
					case 47: // (0x2f) laload
						break;
					case 48: // (0x30) faload
						break;
					case 49: // (0x31) daload
						break;
					case 50: // (0x32) aaload
						break;
					case 51: // (0x33) baload
						break;
					case 52: // (0x34) caload
						break;
					case 53: // (0x35) saload
						break;
					case 54: // (0x36) istore
						break;
					case 55: // (0x37) lstore
						break;
					case 56: // (0x38) fstore
						break;
					case 57: // (0x39) dstore
						break;
					case 58: // (0x3a) astore
						break;
					case 59: // (0x3b) istore_0
					case 60: // (0x3c) istore_1
					case 61: // (0x3d) istore_2
					case 62: // (0x3e) istore_3
						break;
					case 63: // (0x3f) lstore_0
					case 64: // (0x40) lstore_1
					case 65: // (0x41) lstore_2
					case 66: // (0x42) lstore_3
						break;
					case 67: // (0x43) fstore_0
					case 68: // (0x44) fstore_1
					case 69: // (0x45) fstore_2
					case 70: // (0x46) fstore_3
						break;
					case 71: // (0x47) dstore_0
					case 72: // (0x48) dstore_1
					case 73: // (0x49) dstore_2
					case 74: // (0x4a) dstore_3
						break;
					case 75: // (0x4b) astore_0
					case 76: // (0x4c) astore_1
					case 77: // (0x4d) astore_2
					case 78: // (0x4e) astore_3
						break;
					case 79: // (0x4f) iastore
						break;
					case 80: // (0x50) lastore
						break;
					case 81: // (0x51) fastore
						break;
					case 82: // (0x52) dastore
						break;
					case 83: // (0x53) aastore
						break;
					case 84: // (0x54) bastore
						break;
					case 85: // (0x55) castore
						break;
					case 86: // (0x56) sastore
						break;
					case 87: // (0x57) pop
						break;
					case 88: // (0x58) pop2
						break;
					case 89: // (0x59) dup
						break;
					case 90: // (0x5a) dup_x1
						break;
					case 91: // (0x5b) dup_x2
						break;
					case 92: // (0x5c) dup2
						break;
					case 93: // (0x5d) dup2_x1
						break;
					case 94: // (0x5e) dup2_x2
						break;
					case 95: // (0x5f) swap
						break;
					case 96: // (0x60) iadd
						break;
					case 97: // (0x61) ladd
						break;
					case 98: // (0x62) fadd
						break;
					case 99: // (0x63) dadd
						break;
					case 100: // (0x64) isub
						break;
					case 101: // (0x65) lsub
						break;
					case 102: // (0x66) fsub
						break;
					case 103: // (0x67) dsub
						break;
					case 104: // (0x68) imul
						break;
					case 105: // (0x69) lmul
						break;
					case 106: // (0x6a) fmul
						break;
					case 107: // (0x6b) dmul
						break;
					case 108: // (0x6c) idiv
						break;
					case 109: // (0x6d) ldiv
						break;
					case 110: // (0x6e) fdiv
						break;
					case 111: // (0x6f) ddiv
						break;
					case 112: // (0x70) irem
						break;
					case 113: // (0x71) lrem
						break;
					case 114: // (0x72) frem
						break;
					case 115: // (0x73) drem
						break;
					case 116: // (0x74) ineg
						break;
					case 117: // (0x75) lneg
						break;
					case 118: // (0x76) fneg
						break;
					case 119: // (0x77) dneg
						break;
					case 120: // (0x78) ishl
						break;
					case 121: // (0x79) lshl
						break;
					case 122: // (0x7a) ishr
						break;
					case 123: // (0x7b) lshr
						break;
					case 124: // (0x7c) iushr
						break;
					case 125: // (0x7d) lushr
						break;
					case 126: // (0x7e) iand
						break;
					case 127: // (0x7f) land
						break;
					case 128: // (0x80) ior
						break;
					case 129: // (0x81) lor
						break;
					case 130: // (0x82) ixor
						break;
					case 131: // (0x83) lxor
						break;
					case 132: // (0x84) iinc
						break;
					case 133: // (0x85) i2l
						break;
					case 134: // (0x86) i2f
						break;
					case 135: // (0x87) i2d
						break;
					case 136: // (0x88) l2i
						break;
					case 137: // (0x89) l2f
						break;
					case 138: // (0x8a) l2d
						break;
					case 139: // (0x8b) f2i
						break;
					case 140: // (0x8c) f2l
						break;
					case 141: // (0x8d) f2d
						break;
					case 142: // (0x8e) d2i
						break;
					case 143: // (0x8f) d2l
						break;
					case 144: // (0x90) d2f
						break;
					case 145: // (0x91) i2b
						break;
					case 146: // (0x92) i2c
						break;
					case 147: // (0x93) i2s
						break;
					case 148: // (0x94) lcmp
						break;
					case 149: // (0x95) fcmpl
						break;
					case 150: // (0x96) fcmpg
						break;
					case 151: // (0x97) dcmpl
						break;
					case 152: // (0x98) dcmpg
						break;
					case 153: // (0x99) ifeq
						break;
					case 154: // (0x9a) ifne
						break;
					case 155: // (0x9b) iflt
						break;
					case 156: // (0x9c) ifge
						break;
					case 157: // (0x9d) ifgt
						break;
					case 158: // (0x9e) ifle
						break;
					case 159: // (0x9f) if_icmpeq
						break;
					case 160: // (0xa0) if_icmpne
						break;
					case 161: // (0xa1) if_icmplt
						break;
					case 162: // (0xa2) if_icmpge
						break;
					case 163: // (0xa3) if_icmpgt
						break;
					case 164: // (0xa4) if_icmple
						break;
					case 165: // (0xa5) if_acmpeq
						break;
					case 166: // (0xa6) if_acmpne
						break;
					case 167: // (0xa7) goto
						break;
					case 168: // (0xa8) jsr
						break;
					case 169: // (0xa9) ret
						break;
					case 170: // (0xaa) tableswitch
						break;
					case 171: // (0xab) lookupswitch
						break;
					case 172: // (0xac) ireturn
						break;
					case 173: // (0xad) lreturn
						break;
					case 174: // (0xae) freturn
						break;
					case 175: // (0xaf) dreturn
						break;
					case 176: // (0xb0) areturn
						break;
					case 177: // (0xb1) return
						break;
					case 178: // (0xb2) getstatic
						break;
					case 179: // (0xb3) putstatic
						break;
					case 180: // (0xb4) getfield
						break;
					case 181: // (0xb5) putfield
						int idx = getIndex(code[index+1], code[index+2]);
						index+=2;
						Debug.printDebug(classFile.constant_pool[idx].ToString());
						break;
					case 182: // (0xb6) invokevirtual
						idx = getIndex(code[index+1], code[index+2]);
						index+=2;
						Debug.printDebug(classFile.constant_pool[idx].ToString());
						break;
					case 183: // (0xb7) invokespecial
						// Invoke instance method; special handling for superclass, private, and instance initialization method invocations
						// Two operands
						idx = getIndex(code[index+1], code[index+2]);
						index+=2;
						Debug.printDebug(classFile.constant_pool[idx].ToString());
						break;
					case 184: // (0xb8) invokestatic
						break;
					case 185: // (0xb9) invokeinterface
						break;
					case 186: // (0xba) xxxunusedxxx
						break;
					case 187: // (0xbb) new
						break;
					case 188: // (0xbc) newarray
						break;
					case 189: // (0xbd) anewarray
						break;
					case 190: // (0xbe) arraylength
						break;
					case 191: // (0xbf) athrow
						break;
					case 192: // (0xc0) checkcast
						break;
					case 193: // (0xc1) instanceof
						break;
					case 194: // (0xc2) monitorenter
						break;
					case 195: // (0xc3) monitorexit
						break;
					case 196: // (0xc4) wide
						break;
					case 197: // (0xc5) multianewarray
						break;
					case 198: // (0xc6) ifnull
						break;
					case 199: // (0xc7) ifnonnull
						break;
					case 200: // (0xc8) goto_w
						break;
					case 201: // (0xc9) jsr_w
						break;
						/*
						 * _quick opcodes:
						 */
					case 203: // (0xcb) ldc_quick
						break;
					case 204: // (0xcc) ldc_w_quick
						break;
					case 205: // (0xcd) ldc2_w_quick
						break;
					case 206: // (0xce) getfield_quick
						break;
					case 207: // (0xcf) putfield_quick
						break;
					case 208: // (0xd0) getfield2_quick
						break;
					case 209: // (0xd1) putfield2_quick
						break;
					case 210: // (0xd2) getstatic_quick
						break;
					case 211: // (0xd3) putstatic_quick
						break;
					case 212: // (0xd4) getstatic2_quick
						break;
					case 213: // (0xd5) putstatic2_quick
						break;
					case 214: // (0xd6) invokevirtual_quick
						break;
					case 215: // (0xd7) invokenonvirtual_quick
						break;
					case 216: // (0xd8) invokesuper_quick
						break;
					case 217: // (0xd9) invokestatic_quick
						break;
					case 218: // (0xda) invokeinterface_quick
						break;
					case 219: // (0xdb) invokevirtualobject_quick
						break;
					case 221: // (0xdd) new_quick
						break;
					case 222: // (0xde) anewarray_quick
						break;
					case 223: // (0xdf) multianewarray_quick
						break;
					case 224: // (0xe0) checkcast_quick
						break;
					case 225: // (0xe1) instanceof_quick
						break;
					case 226: // (0xe2) invokevirtual_quick_w
						break;
					case 227: // (0xe3) getfield_quick_w
						break;
					case 228: // (0xe4) putfield_quick_w
						break;
						/*
						 * reserved opcodes:
						 */
					case 202: // (0xca) breakpoint
						break;
					case 254: // (0xfe) impdep1
						break;
					case 255: // (0xff) impdep2
						break;
				}
				index++;
				Debug.printDebug("");
				if(count++ > 8) break;
			}
		}
	}
}