# Build Retro AI on Windows

Use PowerShell 7 and an **i686** MinGW-w64 compiler. The development build used a 32-bit w64devkit toolchain. Check that gcc -dumpmachine prints i686-w64-mingw32. Run from the repository root with the toolchain bin directory on PATH.

~~~powershell
./build.ps1 -Test
~~~

Alternatively pass -ToolchainBin with the path to the compiler bin directory. The script compiles for i586 with x87, disables SSE and SSE2, sets the Windows subsystem to 5.1 and links the runtime statically. No model download or training is needed. The output folder is build/BWRETRO. The checks use a separate copy under build/test-* and run a game, exercise prompt editing, write both stories and create an image. These checks do not emulate XP.

## Contents

* src/retro.c contains the native UI, worker dispatch and story loop.
* src/parts.h and src/forward.h implement the model packer and streamed forward pass.
* src/run.c and src/win.* are adapted upstream C code. The upstream training or demo CLI is excluded from the build.
* src/art.h contains the neural game and sprite inference, text parsing and bitmap renderer.
* src/scan.c is the read-only inspector. The older standalone tool’s unused extraction and firmware commands are omitted.
* models contains the embedded assets and prepacked 15M files. The 260K model and both tokenizers are included in RETRO.EXE at build time.

## Optional model work on the development PC

To repack the 15M model, put RETRO.EXE in an empty writable directory. Use **Pack 15M file** on [stories15M.bin](https://huggingface.co/karpathy/tinyllamas/resolve/0bd21da7698eaf29a0d7de3992de8a46ef624add/stories15M.bin) with SHA-256 CD590644D963867A2B6E5A1107F51FAD663C41D79C149FBECBBB1F95FA81F49A. An existing STORY15 directory prevents overwriting. The part headers use a non-cryptographic checksum to catch transfer errors. Only use trusted weights.

The two original training scripts require Python, PyTorch, NumPy and Pillow. Training is optional. Use a disposable checkout to replace model files. Example commands from the repository root follow.

~~~powershell
python training/train.py models/ART.BIN
python training/train-xp-game-policy.py models
./build.ps1 -Test
~~~

The story models are supplied pretrained. Neither script trains a language model. Training results may vary with hardware and library versions.
