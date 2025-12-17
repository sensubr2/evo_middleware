#!/usr/bin/env python3
"""
Image Header Generator for Raw Bitmap Data
Adds appropriate headers to raw bitmap data from PNG decoding
Filename format: img_<sequence>_<width>_<height>.raw
Example: img_0006_355_47.raw (355x47 pixels, sequence 0006, 4 bytes per pixel RGBA)
Bytes per pixel is always set to 4 (RGBA format)
"""

import struct
import os
import re
from enum import Enum
from pathlib import Path

class ImageFormat(Enum):
    BMP = 1
    PPM = 2
    RAW_CUSTOM = 3

class ColorFormat(Enum):
    RGB = "RGB"
    RGBA = "RGBA"
    ARGB = "ARGB"
    BGRA = "BGRA"
    GRAY = "GRAY"

class DataFormat(Enum):
    DENSE = 1
    SPARSE = 2

class ImageHeaderGenerator:
    def __init__(self, width, height, bpp, color_format, byte_order='little'):
        """
        Initialize image header generator
        
        Args:
            width: Image width in pixels
            height: Image height in pixels
            bpp: Bytes per pixel (1, 2, 3, 4)
            color_format: ColorFormat enum value
            byte_order: 'little' or 'big' endian
        """
        self.width = width
        self.height = height
        self.bpp = bpp  # bytes per pixel
        self.bpp_bits = bpp * 8  # bits per pixel
        self.color_format = color_format
        self.byte_order = byte_order
    
    def deserialize_sparse_to_dense(self, sparse_data):
        """
        Convert sparse format to dense bitmap
        
        Sparse Format Structure:
            - Bytes 0-3: num_chunks (uint32_t, little-endian)
            - For each chunk:
                - Bytes 0-3: offset in dense data (uint32_t)
                - Bytes 4-7: chunk size (uint32_t)
                - Bytes 8+: actual chunk data
        
        Args:
            sparse_data: Raw sparse format bytes
            
        Returns:
            Dense bitmap data (zero-filled where sparse regions exist)
        """
        expected_size = self.width * self.height * self.bpp
        dense_data = bytearray(expected_size)
        
        try:
            offset = 0
            num_chunks = struct.unpack('<I', sparse_data[offset:offset+4])[0]
            offset += 4
            
            print(f"  Deserializing sparse format: {num_chunks} chunks")
            
            for chunk_idx in range(num_chunks):
                if offset + 8 > len(sparse_data):
                    print(f"  ✗ Error: Not enough data for chunk {chunk_idx} metadata")
                    return None
                
                chunk_offset = struct.unpack('<I', sparse_data[offset:offset+4])[0]
                chunk_size = struct.unpack('<I', sparse_data[offset+4:offset+8])[0]
                offset += 8
                
                if offset + chunk_size > len(sparse_data):
                    print(f"  ✗ Error: Not enough data for chunk {chunk_idx} ({chunk_size} bytes)")
                    return None
                
                # Check for buffer overflow before copying chunk data
                if chunk_offset + chunk_size > expected_size:
                    print(f"  ✗ Error: Chunk {chunk_idx} (offset={chunk_offset}, size={chunk_size}) exceeds dense buffer size ({expected_size})")
                    return None
                
                # Copy chunk data to dense buffer at specified offset
                chunk_data = sparse_data[offset:offset+chunk_size]
                dense_data[chunk_offset:chunk_offset+chunk_size] = chunk_data
                offset += chunk_size
                
                print(f"    Chunk {chunk_idx+1}: offset={chunk_offset}, size={chunk_size}")
            
            print(f"  ✓ Successfully deserialized sparse data to dense format")
            print(f"    Expected size: {expected_size}, Sparse metadata size: {offset}, Total input: {len(sparse_data)}")
            return bytes(dense_data)
            
        except struct.error as e:
            print(f"  ✗ Error parsing sparse format: {str(e)}")
            return None
        except Exception as e:
            print(f"  ✗ Error during sparse deserialization: {str(e)}")
            return None
        
    def generate_bmp_header(self, palette_data=None):
        """Generate BMP file header and DIB header"""
        
        # Calculate sizes
        row_size = ((self.width * self.bpp_bits + 31) // 32) * 4
        pixel_data_size = row_size * self.height
        palette_size = len(palette_data) if palette_data else 0
        
        # BMP File Header (14 bytes)
        file_header = bytearray(14)
        file_header[0:2] = b'BM'  # Signature
        file_size = 14 + 40 + palette_size + pixel_data_size
        file_header[2:6] = struct.pack('<I', file_size)
        file_header[6:10] = struct.pack('<I', 0)  # Reserved
        file_header[10:14] = struct.pack('<I', 14 + 40 + palette_size)  # Offset to pixel data
        
        # DIB Header (BITMAPINFOHEADER - 40 bytes)
        dib_header = bytearray(40)
        dib_header[0:4] = struct.pack('<I', 40)  # Header size
        dib_header[4:8] = struct.pack('<i', self.width)
        dib_header[8:12] = struct.pack('<i', -self.height)  # Use negative for top-down storage
        dib_header[12:14] = struct.pack('<H', 1)  # Planes
        dib_header[14:16] = struct.pack('<H', self.bpp_bits)  # Bits per pixel
        dib_header[16:20] = struct.pack('<I', 0)  # Compression (0 = none)
        dib_header[20:24] = struct.pack('<I', pixel_data_size)
        dib_header[24:28] = struct.pack('<i', 2835)  # X pixels per meter
        dib_header[28:32] = struct.pack('<i', 2835)  # Y pixels per meter
        dib_header[32:36] = struct.pack('<I', 0 if not palette_data else 256)  # Palette colors
        dib_header[36:40] = struct.pack('<I', 0)  # Important colors
        
        header = file_header + dib_header
        if palette_data:
            header += palette_data
            
        return header
    
    def generate_ppm_header(self, is_ascii=False):
        """Generate PPM (Portable Pixmap) header"""
        max_val = 255
        
        if is_ascii:
            header = f"P3\n".encode()
        else:
            header = f"P6\n".encode()
            
        header += f"# Image: {self.width}x{self.height}, Format: {self.color_format.value}, BPP: {self.bpp}\n".encode()
        header += f"{self.width} {self.height}\n".encode()
        header += f"{max_val}\n".encode()
        
        return header
    
    def generate_custom_header(self):
        """Generate custom raw image header"""
        header = bytearray()
        
        # Custom signature
        header += b'RAWIMG'  # 6 bytes
        
        # Version
        header += struct.pack('<H', 1)  # 2 bytes
        
        # Image dimensions
        header += struct.pack('<I', self.width)   # 4 bytes
        header += struct.pack('<I', self.height)  # 4 bytes
        
        # Color info
        header += struct.pack('<B', self.bpp)  # 1 byte
        header += self.color_format.value.encode().ljust(8, b'\x00')  # 8 bytes
        
        # Byte order
        header += struct.pack('<B', 1 if self.byte_order == 'little' else 0)  # 1 byte
        
        # Reserved
        header += b'\x00' * 10  # 10 bytes padding
        
        return bytes(header)
    
    def add_header_to_file(self, input_file, output_file, format_type=ImageFormat.BMP, 
                          palette_file=None, is_ascii_ppm=False, data_format=DataFormat.DENSE):
        """
        Add header to raw bitmap data
        
        Args:
            input_file: Path to raw bitmap file
            output_file: Path to output file
            format_type: ImageFormat enum value
            palette_file: Optional palette file (for 8-bit images)
            is_ascii_ppm: Use ASCII format for PPM
            data_format: DataFormat enum (DENSE or SPARSE) - default is DENSE
        """
        
        try:
            # Read raw bitmap data
            with open(input_file, 'rb') as f:
                input_data = f.read()
            
            # Convert sparse to dense if needed
            if data_format == DataFormat.SPARSE:
                print(f"Converting sparse format to dense...")
                bitmap_data = self.deserialize_sparse_to_dense(input_data)
                if bitmap_data is None:
                    print(f"✗ Failed to deserialize sparse data")
                    return False
            else:
                bitmap_data = input_data
            
            # Load palette if provided
            palette_data = None
            if palette_file and os.path.exists(palette_file):
                with open(palette_file, 'rb') as f:
                    palette_data = f.read()
            
            # Generate appropriate header
            if format_type == ImageFormat.BMP:
                header = self.generate_bmp_header(palette_data)
            elif format_type == ImageFormat.PPM:
                header = self.generate_ppm_header(is_ascii_ppm)
            elif format_type == ImageFormat.RAW_CUSTOM:
                header = self.generate_custom_header()
            else:
                raise ValueError(f"Unsupported format: {format_type}")
            
            # Write header + bitmap data
            with open(output_file, 'wb') as f:
                f.write(header)
                f.write(bitmap_data)
            
            print(f"✓ Successfully created: {output_file}")
            print(f"  Format: {format_type.name}")
            print(f"  Data Format: {'SPARSE (converted to dense)' if data_format == DataFormat.SPARSE else 'DENSE'}")
            print(f"  Dimensions: {self.width}x{self.height}")
            print(f"  Bytes Per Pixel: {self.bpp}")
            print(f"  Color Format: {self.color_format.value}")
            print(f"  File size: {len(header) + len(bitmap_data)} bytes")
            print(f"  Header size: {len(header)} bytes")
            print(f"  Bitmap data size: {len(bitmap_data)} bytes")
            
            return True
            
        except FileNotFoundError as e:
            print(f"✗ File not found: {str(e)}")
            return False
        except Exception as e:
            print(f"✗ Error: {str(e)}")
            return False

def parse_filename(filename):
    """
    Parse filename in format: img_<sequence>_<width>_<height>_*.raw
    Examples:
        - img_0006_355_47.raw (basic format)
        - img_0085_710_581_01Dec2025_08_15_29_PD.raw (extended format with timestamp and suffix)
    
    Returns: (width, height) or None if parsing fails
    Note: bytes_per_pixel is always set to 4 (RGBA)
    """
    # Pattern matches: img_<digits>_<width>_<height>_<anything>.raw or img_<digits>_<width>_<height>.raw
    pattern = r'img_\d+_(\d+)_(\d+)(?:_.+)?\.raw'
    match = re.match(pattern, os.path.basename(filename))
    
    if match:
        width = int(match.group(1))
        height = int(match.group(2))
        return width, height
    
    return None

def interactive_mode():
    """Interactive mode for processing raw bitmap files"""
    
    print("=" * 70)
    print("Image Header Generator for Raw Bitmap Data")
    print("Filename Format: img_<sequence>_<width>_<height>.raw")
    print("Example: img_0006_355_47.raw (355x47, sequence 0006, 4 bytes per pixel RGBA)")
    print("=" * 70)
    
    # Get input file
    input_file = input("\nEnter input raw bitmap file path: ").strip()
    
    if not os.path.exists(input_file):
        print(f"✗ File not found: {input_file}")
        return
    
    # Parse filename
    bytes_per_pixel = 4  # Always use 4 bytes per pixel (RGBA)
    parsed = parse_filename(input_file)
    if parsed:
        width, height = parsed
        print(f"\n✓ Parsed filename successfully:")
        print(f"  Width: {width}")
        print(f"  Height: {height}")
        print(f"  Bytes Per Pixel: {bytes_per_pixel} (fixed for RGBA)")
        
        # Confirm or override
        confirm = input("\nUse parsed values? (y/n, default=y): ").lower()
        if confirm == 'n':
            width = int(input("Enter width (pixels): "))
            height = int(input("Enter height (pixels): "))
    else:
        print(f"⚠ Could not parse filename. Please enter values manually.")
        width = int(input("Enter width (pixels): "))
        height = int(input("Enter height (pixels): "))
    
    # Data format (default DENSE)
    print("\nData Format options:")
    print("  1 - DENSE (default) - Direct binary data, no conversion")
    print("  2 - SPARSE - Compressed format with chunks, will convert to dense")
    data_format_choice = input("Select data format (default=1): ").strip() or "1"
    
    data_format_map = {
        '1': DataFormat.DENSE,
        '2': DataFormat.SPARSE
    }
    data_format = data_format_map.get(data_format_choice, DataFormat.DENSE)
    print(f"✓ Selected: {data_format.name}")
    
    # Color format (default RGBA)
    print("\nColor Format options:")
    print("  1 - RGB")
    print("  2 - RGBA (default)")
    print("  3 - ARGB")
    print("  4 - BGRA")
    print("  5 - GRAY")
    color_choice = input("Select color format (default=2): ").strip() or "2"
    
    color_map = {
        '1': ColorFormat.RGB, 
        '2': ColorFormat.RGBA, 
        '3': ColorFormat.ARGB, 
        '4': ColorFormat.BGRA, 
        '5': ColorFormat.GRAY
    }
    color_format = color_map.get(color_choice, ColorFormat.RGBA)
    print(f"✓ Selected: {color_format.value}")
    
    # Byte order
    byte_order_choice = input("\nLittle-endian? (y/n, default=y): ").lower()
    byte_order = 'little' if byte_order_choice != 'n' else 'big'
    print(f"✓ Byte order: {byte_order}-endian")
    
    # Output format
    print("\nOutput Format options:")
    print("  1 - BMP (default)")
    print("  2 - PPM")
    print("  3 - RAW_CUSTOM")
    format_choice = input("Select output format (default=1): ").strip() or "1"
    
    format_map = {
        '1': ImageFormat.BMP, 
        '2': ImageFormat.PPM, 
        '3': ImageFormat.RAW_CUSTOM
    }
    output_format = format_map.get(format_choice, ImageFormat.BMP)
    print(f"✓ Selected: {output_format.name}")
    
    # Output file path
    input_path = Path(input_file)
    default_output = input_path.parent / f"{input_path.stem}_with_header.{output_format.name.lower()}"
    
    output_file = input(f"\nEnter output file path (default={default_output}): ").strip()
    if not output_file:
        output_file = str(default_output)
    
    # Create generator and process
    generator = ImageHeaderGenerator(width, height, bytes_per_pixel, color_format, byte_order)
    generator.add_header_to_file(input_file, output_file, output_format, data_format=data_format)
    
    print("\n" + "=" * 70)
    print("Done!")

def batch_mode():
    """Batch process multiple raw files in a directory"""
    
    print("=" * 70)
    print("Batch Image Header Generator")
    print("=" * 70)
    
    directory = input("\nEnter directory containing .raw files: ").strip()
    
    if not os.path.isdir(directory):
        print(f"✗ Directory not found: {directory}")
        return
    
    # Find all .raw files
    raw_files = list(Path(directory).glob("*.raw"))
    
    if not raw_files:
        print(f"✗ No .raw files found in {directory}")
        return
    
    print(f"\n✓ Found {len(raw_files)} .raw files")
    
    # Get data format
    print("\nData Format options:")
    print("  1 - DENSE (default) - Direct binary data, no conversion")
    print("  2 - SPARSE - Compressed format with chunks, will convert to dense")
    data_format_choice = input("Select data format (default=1): ").strip() or "1"
    
    data_format_map = {
        '1': DataFormat.DENSE,
        '2': DataFormat.SPARSE
    }
    data_format = data_format_map.get(data_format_choice, DataFormat.DENSE)
    print(f"✓ Selected: {data_format.name}")
    
    # Get output format
    print("\nOutput Format options:")
    print("  1 - BMP (default)")
    print("  2 - PPM")
    print("  3 - RAW_CUSTOM")
    format_choice = input("Select output format (default=1): ").strip() or "1"
    
    format_map = {
        '1': ImageFormat.BMP, 
        '2': ImageFormat.PPM, 
        '3': ImageFormat.RAW_CUSTOM
    }
    output_format = format_map.get(format_choice, ImageFormat.BMP)
    
    # Get output directory
    output_dir = input(f"\nEnter output directory (default={directory}): ").strip()
    if not output_dir:
        output_dir = directory
    
    os.makedirs(output_dir, exist_ok=True)
    
    # Process each file
    successful = 0
    failed = 0
    
    for raw_file in raw_files:
        print(f"\nProcessing: {raw_file.name}")
        
        parsed = parse_filename(str(raw_file))
        if not parsed:
            print(f"  ✗ Could not parse filename, skipping...")
            failed += 1
            continue
        
        width, height = parsed
        bytes_per_pixel = 4  # Always use 4 bytes per pixel (RGBA)
        generator = ImageHeaderGenerator(width, height, bytes_per_pixel, ColorFormat.RGBA, 'little')
        
        output_file = Path(output_dir) / f"{raw_file.stem}_with_header.{output_format.name.lower()}"
        
        if generator.add_header_to_file(str(raw_file), str(output_file), output_format, data_format=data_format):
            successful += 1
        else:
            failed += 1
    
    print("\n" + "=" * 70)
    print(f"Batch processing complete: {successful} successful, {failed} failed")
    print("=" * 70)

if __name__ == "__main__":
    print("\nImage Header Generator - Main Menu")
    print("=" * 70)
    print("1 - Interactive mode (single file)")
    print("2 - Batch mode (process directory)")
    print("3 - Exit")
    
    choice = input("\nSelect mode (default=1): ").strip() or "1"
    
    if choice == "1":
        interactive_mode()
    elif choice == "2":
        batch_mode()
    else:
        print("Exiting...")
