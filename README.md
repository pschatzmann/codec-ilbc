# iLBC

__Internet Low Bitrate Codec__ (iLBC) is a royalty-free narrowband speech audio coding format and an open-source reference implementation codec, developed by Global IP Solutions (GIPS) formerly Global IP Sound (acquired by Google Inc in 2011).

The bitrate is fixed at 15.2 kbit/s for 20 ms frames, 13.33 kbit/s for 30 ms frames as is the frame size (304 bits per block for 20 ms frames, 400 bits per block for 30 ms frames).
iLBC handles lost frames through graceful speech quality degradation with a sampling frequency of 8 kHz/16 bit (160 samples for 20 ms frames, 240 samples for 30 ms frames).

### Installation in Arduino

You can download the library as zip and call include Library -> zip library. Or you can git clone this project into the Arduino libraries folder e.g. with

```
cd  ~/Documents/Arduino/libraries
git clone https://github.com/pschatzmann/arduino-libilbc.git
```

I recommend to use git because you can easily update to the latest version just by executing the ```git pull``` command in the project folder.

### CMake

The project can be used with CMake (target `codec-ilbc`), e.g. with `add_subdirectory()` or as an ESP-IDF component. Build and run the tests with

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

### Origin of the Source Code

The codec in [src/ilbc_src](src/ilbc_src) is the floating point ANSI-C reference implementation published in Appendix A of [RFC 3951](https://www.rfc-editor.org/rfc/rfc3951) _Internet Low Bit Rate Codec (iLBC)_, dated December 2004 (Experimental, developed from `draft-ietf-avt-ilbc-codec-05`). The source files carry no version number of their own, so the RFC is the version reference. It is not the fixed point implementation which is part of the WebRTC code base.

The code was compared with the RFC text on 2026-12-30, ignoring comments, whitespace and page breaks. The differences are:

- `iLBC_define.h`: the definitions of `EPS`, `PI` and `TWO_PI` are protected with `#ifndef` guards, to avoid clashes with existing macros.
- `iCBSearch.c`: `*ppe+=(*pp)*(*pp++);` was changed (twice) to `*ppe+=(*pp)*(*pp); pp++;`, which removes undefined behaviour in C.
- `iLBC_encode.c` and `iLBC_decode.c`: `memcpy` was replaced by `memmove` where source and destination overlap (4 places).
- The command line test program `iLBC_test.c` is not included.

All other files match. [src/iLBC.h](src/iLBC.h) is an addition of this library which provides the C++ (Arduino) API.

__Upstream changes:__ as of 2026-12-30, RFC 3951 has not been updated or obsoleted and no errata are listed for it, so there are no newer changes to this code to merge.

### License

- The library is distributed under the 3-clause BSD license of the WebRTC project: see [COPYING](COPYING). Google acquired GIPS and made [iLBC available under the same license as WebRTC](https://webrtc.github.io/webrtc-org/license/ilbc-freeware/).
- The headers of the codec source files still contain the original notice `Copyright (C) The Internet Society (2004). All Rights Reserved.` from RFC 3951, which is subject to the rights and restrictions of [BCP 78](https://www.rfc-editor.org/info/bcp78).
- WebRTC also publishes an [additional patent grant](https://webrtc.github.io/webrtc-org/license/additional-ip-grant/). It refers to the implementation distributed by Google as part of WebRTC, so do not assume that it covers this code.
