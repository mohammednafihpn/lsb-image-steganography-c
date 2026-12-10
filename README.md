# LSB Image Steganography in C

A modular command-line steganography utility written in C that embeds and extracts secret text files inside uncompressed 24-bit Bitmap (`.bmp`) images using Least Significant Bit (LSB) manipulation.

---

## Project Overview

Steganography conceals sensitive data inside an ordinary carrier medium without altering its visible appearance. Because 24-bit BMP images store raw, uncompressed RGB pixel bytes (1 byte per color channel), modifying the least significant bit of each byte alters color intensity by at most `1/255`—imperceptible to the human eye.

This utility implements a sequential, self-describing binary framing protocol inside the carrier pixel bytes immediately following the 54-byte BMP header:

```text
[ 54-Byte BMP Header ] -> [ Magic String ("#*") ] -> [ Extension Size (32-bit) ] -> [ Extension (".txt") ] -> [ Secret Data Size (32-bit) ] -> [ Secret Payload ] -> [ Remaining Carrier Pixels ]
```

---

## Key Features & Edge-Case Validations
* **BMP Capacity Verification:** Parses image width and height directly from binary header offset `18` (`width * height * 3`) and verifies that available pixel capacity exceeds `54 + (magic_len + 4 + extn_len + 4 + secret_size) * 8` bytes before writing.
* **Strict CLI Argument & Extension Validation:** Validates operation flags (`-e`, `-d`), enforces `.bmp` carrier and `.txt` payload extensions, and falls back to safe default filenames (`stego.bmp` for encoding, `output` for decoding) when optional output arguments are omitted.
* **Magic String Authentication:** Embeds a `MAGIC_STRING` signature (`"#*"`) immediately after the 54-byte header; decoding aborts immediately if an unencoded or tampered image is supplied.
* **Dynamic Metadata Framing:** Encodes 32-bit integer sizes for both the file extension and secret payload so the decoder reconstructs the exact output filename and byte count without hardcoded lengths.
* **Stream Flushing & Byte-by-Byte Verification:** Explicitly closes output file streams (`fclose`) to flush buffered I/O to disk and runs an automated byte-level comparison (`verify_files`) confirming exact equivalence between the original and decoded files.
* **ANSI Color-Coded CLI Diagnostics:** Highlights validation steps, stage completions, warnings, and errors in the terminal for rapid debugging.

---

## Core Data Structures & Algorithms Used
* **Context Structures (`EncodeInfo` & `DecodeInfo`):** Encapsulate file pointers (`FILE *`), filenames, image capacity metrics, extension buffers, and payload byte sizes passed by reference across pipeline stages.
* **MSB-First Bitwise LSB Substitution (`encode_byte_to_lsb` / `encode_size_to_lsb`):**
  * Clears the target pixel byte's LSB via bitmasking (`image_buffer[i] & 0xFE`).
  * Extracts each bit of an 8-bit `char` or 32-bit `int` from most significant bit to least significant bit (`(data >> (7 - i)) & 1`).
  * Sets the pixel LSB via bitwise OR (`image_buffer[i] | bit`).
* **Bitwise LSB Reconstruction (`decode_byte_from_lsb` / `decode_size_from_lsb`):**
  * Masks each incoming pixel byte (`image_buffer[i] & 0x01`) and shifts it back into position (`*data |= (bit << (7 - i))`) across 8-byte (character) or 32-byte (integer) sliding windows.
* **Binary File Stream Offset Management:** Uses `fseek()`, `ftell()`, and `rewind()` to read BMP dimensions at byte 18, calculate secret payload size at `SEEK_END`, and jump past the 54-byte BMP header during decoding.

---

## File Architecture Tree

```text
lsb-image-steganography-c/
├── common.h          # Shared MAGIC_STRING ("#*") signature macro
├── types.h           # Custom typedefs (uint) and enums (Status, OperationType)
├── encode.h          # EncodeInfo struct definition and encoding prototypes
├── encode.c          # Capacity checks, BMP header copy, and LSB encoding engine
├── decode.h          # DecodeInfo struct definition and decoding prototypes
├── decode.c          # Magic string check, LSB decoding engine, and file verifier
├── test_encode.c     # Main CLI driver, argument router, and ANSI status output
├── secret.txt        # Sample secret text file for testing
└── README.md         # Project documentation
```

---

## Compile & Run Commands

### Compile with GCC
```bash
gcc -Wall -Wextra test_encode.c encode.c decode.c -o lsb_steg
```

### Execute Encoding & Decoding
```bash
# Encode secret.txt into a 24-bit BMP image -> produces stego.bmp
./lsb_steg -e beautiful.bmp secret.txt stego.bmp

# Decode hidden data from stego.bmp -> produces output.txt
./lsb_steg -d stego.bmp output
```

---

## Sample Terminal Session

```text
$ gcc -Wall -Wextra test_encode.c encode.c decode.c -o lsb_steg

$ ./lsb_steg -e beautiful.bmp secret.txt stego.bmp
INFO: Validation Successful
INFO: Opened all files successfully
INFO: Width = 1024
INFO: Height = 768
INFO: Capacity check passed
INFO: Copied BMP header successfully
INFO: Encoded Magic String successfully
INFO: Encoded secret file extension size successfully
INFO: Encoded secret file extension successfully
INFO: Encoded secret file size successfully
INFO: Encoded secret file data successfully
INFO: Copied remaining image data successfully
=========================================
       ENCODING SUCCESSFUL!              
=========================================

$ ./lsb_steg -d stego.bmp output
INFO: Decoding Selected
INFO: Decode argument validation successful
INFO: Opened stego image successfully
INFO: Magic String decoded successfully
INFO: Secret file extension size decoded successfully
INFO: Secret file extension decoded successfully
INFO: Secret file size decoded successfully
INFO: Secret file data decoded successfully
=========================================
       DECODING COMPLETED SUCCESSFULLY!  
=========================================
SUCCESS: secret.txt and output.txt are 100% IDENTICAL!
```
