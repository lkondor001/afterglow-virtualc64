# VirtualC64 core, as used in Afterglow

The Commodore 64 in the app Afterglow for iOS and Android (Bitsmart Global LLC) is built from the core of
[VirtualC64](https://github.com/dirkwhoffmann/virtualc64) by Dirk W. Hoffmann, commit
`0e724e1ccf7610ad4bf363d2ea9549f3e9671b02`. This repository holds the source of that core in the form the app uses.

- First commit: the original files. Second commit: our changes.
- Changed: `ReSID.h`, `ReSID.cpp` and `SIDBase.cpp` (another sound chip is connected), `OpenRoms.h` (emptied), and two `CMakeLists.txt`.
- Left out: the Mac app, the manual, reSID and the MEGA65 Open ROMs. No machine ROMs are included.
- `ReSID.cpp` includes `sid.hpp`, the app's own sound chip. It is a separate work, not derived from VirtualC64, and not part of this repository.

## Licence

VirtualC64's core is available under the [Mozilla Public License 2.0](https://mozilla.org/MPL/2.0/), and so are our changes to its files.
The CPU emulator Peddle is under the MIT License. Other bundled parts keep the licences stated in their files. See also `LICENSE`.

Afterglow is not affiliated with or endorsed by the author of VirtualC64.
