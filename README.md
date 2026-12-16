# PIXELPIPE

PIXELPIPE is a C-based TCP image-processing application. The project is being developed incrementally to explore low-level networking, binary data transfer, image decoding, pixel manipulation, and image encoding using C on Linux.

The current implementation can transfer a binary file over TCP and independently decode an image, convert it to grayscale, and write the result as a PNG. The next development stage is to connect the image-processing module to the TCP server and return the processed image to the client.

## Current status

| Component | Status |
|---|---|
| TCP client/server connection | Implemented |
| Length-prefixed binary transfer | Implemented |
| Reliable send and receive loops | Implemented |
| Binary file integrity verification | Tested |
| Image decoding from memory | Implemented |
| RGB grayscale conversion | Implemented |
| PNG output generation | Implemented |
| Image processing integrated with TCP | Not started |
| Processed image returned to client | Not started |

## Project structure

The project currently uses the following layout:

```text
pixelpipe/
├── client.c
├── server.c
├── net.c
├── net.h
├── image.c
├── image.h
└── tests/
    └── image_test.c
```

The networking and image-processing code are kept in separate modules. This keeps socket communication independent from pixel manipulation and makes each part easier to test.

## 1. TCP client/server communication

The first milestone was to establish a TCP connection between a client and a server using the POSIX socket API.

The server follows this sequence:

```text
socket()
   |
bind()
   |
listen()
   |
accept()
   |
receive / send
   |
close()
```

The client creates a socket, configures the server address, connects to the server, transfers data, and closes its socket.

The implementation uses:

- `AF_INET` for IPv4 addressing.
- `SOCK_STREAM` for TCP.
- `struct sockaddr_in` to represent the IPv4 server address.
- `htons()` to convert the port number to network byte order.
- `INADDR_ANY` to bind the server to its available network interfaces.
- `127.0.0.1` as the loopback address when testing the client and server on the same machine.

The server listens on port `8090` in the current implementation.

### Result

The client successfully connected to the server, and the server accepted the connection. This established the networking foundation for transferring image data.

## 2. Length-prefixed binary transfer

A TCP connection provides a byte stream. It does not preserve the boundaries of individual calls to `send()` and `recv()`. A single send can be received in multiple calls, and a receive call may return fewer bytes than requested.

To define message boundaries, PIXELPIPE uses a length-prefixed protocol.

Each transfer contains:

1. A 4-byte unsigned integer containing the payload size.
2. The binary payload, containing exactly that many bytes.

The size is converted to network byte order with `htonl()` before transmission and converted back with `ntohl()` after reception.

```text
Client                                      Server
  |                                           |
  |------ 4-byte payload length ------------->|
  |                                           |
  |------ image / file bytes ---------------->|
  |                                           |
  |                                  Read the declared
  |                                  number of bytes
  |                                           |
  |<------------- transfer complete ----------|
```

The receiver validates the announced size before allocating memory. The current maximum transfer size is 10 MiB.

### Reliable transfer helpers

The functions `send_all()` and `recv_all()` are implemented in `net.c`.

- `send_all()` loops until the requested number of bytes has been sent or an error occurs.
- `recv_all()` loops until the requested number of bytes has been received or the connection closes or an error occurs.

Both functions track the total number of bytes transferred. This is necessary because TCP does not guarantee that one call will process the entire requested buffer.

### Result

A binary test file was transferred from the client to the server and saved as `received_file_from_client.bin`.

The original and received files were compared using SHA-256:

```bash
sha256sum sample.bin received_file_from_client.bin
```

The hashes matched, confirming that the received file was byte-for-byte identical to the original. The files were also checked with `cmp`.

## 3. Image-processing module

After validating binary transfer, image processing was developed as a separate module.

PIXELPIPE uses the `stb` single-header libraries:

- `stb_image.h` to decode image data.
- `stb_image_write.h` to encode the processed pixel data as PNG.

On Ubuntu or WSL Ubuntu, the development headers can be installed with:

```bash
sudo apt update
sudo apt install libstb-dev
```

The headers are included from the system path:

```c
#include <stb/stb_image.h>
#include <stb/stb_image_write.h>
```

The implementation macros are defined in `image.c`, in one translation unit only:

```c
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb/stb_image_write.h>
```

These macros include the library implementations. They should not be defined in multiple source files, because doing so can produce multiple-definition linker errors.

### Decoding an image

The image-processing function accepts a pointer to compressed image bytes, the byte count, and an output path.

It uses `stbi_load_from_memory()` to decode the image directly from memory. The decoder provides the image width, height, and original channel count. The function requests three output channels so that the decoded pixel buffer has a consistent RGB layout.

For an image with width `W` and height `H`, the RGB buffer contains:

```text
W × H × 3 bytes
```

Each pixel is stored as three consecutive channel values:

```text
[R, G, B] [R, G, B] [R, G, B] ...
```

The decoded buffer is allocated by stb and must be released with `stbi_image_free()`.

### Grayscale conversion

The first implemented operation converts each RGB pixel to grayscale using a weighted luminance approximation:

```c
gray = (299 * r + 587 * g + 114 * b + 500) / 1000;
```

Green contributes more heavily than red, and red contributes more heavily than blue. The additional `500` performs rounding to the nearest integer for this positive integer calculation.

The resulting value is written to all three channels:

```c
pixels[index]     = gray;
pixels[index + 1] = gray;
pixels[index + 2] = gray;
```

The buffer remains in RGB format, but all three channel values are equal for each pixel. This produces a grayscale appearance.

### PNG encoding

After processing, `stbi_write_png()` writes the RGB pixel buffer to a PNG file. The row stride is `width * 3` bytes because each pixel contains three channels.

The decoded pixel buffer is released after encoding.

## 4. Standalone image-processing test

Before connecting image processing to the TCP server, the module was tested independently. This isolates image decoding and pixel processing from network-related issues.

The test program is located at:

```text
tests/image_test.c
```

It performs the following steps:

1. Opens the supplied image in binary mode.
2. Reads the complete file into memory.
3. Calls `convert_to_grayscale()` from `image.c`.
4. Writes the processed image to `grayscale_output.png`.
5. Releases the input buffer and exits with a success or failure status.

### Build and run

From the project root:

```bash
gcc -I. image.c tests/image_test.c -o tests/image_test -lm
```

The `-I.` option adds the project root to the header search path, allowing `tests/image_test.c` to include `image.h`.

The `-lm` option links the system math library, which is required by functions used internally by `stb_image`.

Run the test with an image path:

```bash
./tests/image_test path/to/input-image.jpg
```

The test writes:

```text
grayscale_output.png
```

The output is written to the current working directory from which the test executable is run.

### Image comparison

The following comparison is intended to show the image supplied to `image_test.c` and the generated grayscale PNG. Add the actual test images to the repository using the paths shown below.

| Input image | Grayscale output |
|---|---|
| ![Input image](test_samples/reze.jpg) | ![Grayscale output](output/gray_version.png) |
| Original image supplied to `image_test.c` | Generated by `convert_to_grayscale()` |

To populate this comparison:

1. Create the directory `docs/images/`.
2. Copy the exact input image used for the test to `docs/images/input-image.png` (or convert it to PNG while preserving the original appearance).
3. Copy `grayscale_output.png` to `docs/images/grayscale-output.png`.
4. Commit both images with the README.

The image paths are relative to this README. GitHub will render the two images side by side in the comparison table once those files are present.

### Result

The standalone test successfully decoded the supplied image, converted its pixels to grayscale, and generated `grayscale_output.png`. The generated PNG was opened to verify the visual result.

## Current processing flow

```mermaid
flowchart TD
    A["Input image file"] --> B["image_test.c reads file bytes"]
    B --> C["convert_to_grayscale()"]
    C --> D["stbi_load_from_memory()"]
    D --> E["Decoded RGB pixel buffer"]
    E --> F["Apply grayscale formula to each pixel"]
    F --> G["stbi_write_png()"]
    G --> H["grayscale_output.png"]
```

## Build dependencies

The current standalone image-processing test requires:

- GCC
- Ubuntu or another Linux environment with the POSIX-compatible development toolchain
- `libstb-dev`
- The system math library (`libm`)

Install the stb headers on Ubuntu with:

```bash
sudo apt install build-essential libstb-dev
```

Build the image test with:

```bash
gcc -I. image.c tests/image_test.c -o tests/image_test -lm
```

The TCP client and server are built separately with `net.c`:

```bash
gcc server.c net.c -o server
gcc client.c net.c -o client
```

## Next development stage

The next milestone is to integrate the image-processing module with the existing TCP application.

The planned request-response flow is:

```mermaid
flowchart TD
    A["Client selects an image and operation"] --> B["Client sends request over TCP"]
    B --> C["Server receives and validates image bytes"]
    C --> D["Server decodes image"]
    D --> E["Server applies selected operation"]
    E --> F["Server encodes processed image as PNG"]
    F --> G["Server sends PNG bytes to client"]
    G --> H["Client receives and saves processed image"]
```

This will complete the first end-to-end version of PIXELPIPE. Further work can add more image operations, support multiple simultaneous clients, and improve protocol validation and error handling.
