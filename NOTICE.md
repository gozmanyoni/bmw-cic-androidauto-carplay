Required Notice: Copyright (c) 2026 josemalm32 (https://github.com/josemalm32)

AAPlugin is licensed under the PolyForm Noncommercial License 1.0.0 (LICENSE.md):
free to use, study, modify and share for any noncommercial purpose. Selling it,
selling devices or installation services that include it, or any other commercial
use requires prior written permission from josemalm32.

Third-party components
----------------------
* mbed TLS 3.6.7 (https://github.com/Mbed-TLS/mbedtls), Apache License 2.0,
  included as a git submodule in third_party/mbedtls (unmodified). At build time
  patches/mbedtls-3.6.7-x509-utc-offset.patch is applied to a copy of
  library/x509.c (accepts UTCTime with a numeric timezone, needed by some
  head-unit certificates). The result is compiled into libcicaa.so; binary
  distributions must include the Apache-2.0 license text (the release zip does).

GPLv3 parts (cic_carplay)
-------------------------
The CarPlay receiver, src/carplay/ and the cic_carplay binary built from it, is NOT under
the PolyForm Noncommercial License: it is free software under the GNU General Public
License version 3 only (src/carplay/LICENSE-GPL-3.0.txt, SPDX GPL-3.0-only). It runs as a
separate program; AAPlugin only starts it and reads its video through shared memory.

    Copyright (C) 2026 Valentin Radu <valentin.radu@valinet.ro>
      nbt_carplay, https://github.com/valinet/nbt-android-auto
    Copyright (C) 2026 JayJay3071 and the nbt-android-auto contributors
      https://github.com/JayJay3071/nbt-android-auto (imported at rev 3d1a4164;
      changes there: cp_usb.c, cp_audio.c, cp_iap2.c)
    Copyright (C) 2026 josemalm32 and contributors: the CIC port (files marked
      "Modified 2026", carplay_tls_config.h, test_video_host.c; src/carplay/UPSTREAM.txt)

    This program is free software: you can redistribute it and/or modify it under the
    terms of the GNU General Public License as published by the Free Software Foundation,
    version 3. This program is distributed in the hope that it will be useful, but
    WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
    FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

Based on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI)
  (LIVI is GPL-3.0-or-later; this attribution is required by its section 7(b) terms.)

The CarPlay protocol knowledge (USB, iAP2, AirPlay messages, keys, HID descriptors, audio
format bits) also follows xcertplay (https://github.com/shilapi/xcertplay, GPL-3.0), read
as a reference; no xcertplay code is included.

cic_carplay links only QNX system libraries at run time (libc, libusbdi, libsocket, libm),
which are System Libraries under GPLv3 section 1. Upstream's section 7 permission for BMW
NBT libraries and its binary-release permission (granted to JayJay3071 only) do not apply
to this port and are not needed by it. Corresponding source: this repository at the
release tag, built with tools/build.py --carplay-deps (README.md, "CarPlay").

cic_carplay is statically linked with mbed TLS 3.6.7 (above), and with lwIP 2.2.1
(https://savannah.nongnu.org/projects/lwip, tag STABLE-2_2_1_RELEASE) and Monocypher
4.0.2 (https://monocypher.org, tag 4.0.2), neither included in this repository:

lwIP: Copyright (c) 2001, 2002 Swedish Institute of Computer Science. All rights reserved. Redistribution and use in
source and binary forms, with or without modification, are permitted provided that the following conditions are met:
1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
disclaimer. 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and
the following disclaimer in the documentation and/or other materials provided with the distribution. 3. The name of
the author may not be used to endorse or promote products derived from this software without specific prior written
permission. THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
SUCH DAMAGE.

Monocypher: dual-licensed, used here under CC0-1.0 (public domain) or, as a fallback, the 2-clause BSD license:
Copyright (c) 2017-2023, Loup Vaillant; Copyright (c) 2017-2019, Michael Savage; Copyright (c) 2017-2023, Fabio
Scotoni. All rights reserved. Redistribution and use in source and binary forms, with or without modification, are
permitted provided that the source code and binary redistributions retain this notice and its disclaimer (THE SOFTWARE
IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND).

Open licensing item: cic_carplay is also compiled with three files of this project that
are under PolyForm Noncommercial: src/libcicaa/cicaa_config.h (via carplay_tls_config.h),
patches/mbedtls-3.6.7-x509-utc-offset.patch and the build rules in tools/build.py. Their
copyright holder (josemalm32) needs to make them available under GPL-3.0 as well (for
example "PolyForm-Noncommercial-1.0.0 OR GPL-3.0-only") for binaries of cic_carplay to be
distributable under the GPL; until then, do not distribute cic_carplay binaries.

Not included and not covered by this license: BMW firmware (HmiMain, DSP image,
system libraries; only symbol names and code signatures are referenced), any Apple MFi
accessory certificate or key (MFI.P7B/MFI.PK8: never commit or publish them) and any
Android Auto head-unit certificate. Note: certs/AAHU.CRT and certs/AAHU.KEY are
currently tracked in git (since commit 9c6a433) despite this statement; see README.md.
