# Credits and redistribution

BoltWorks Retro AI was created by Daniel Rydin. See [LICENSE](LICENSE) for the MIT terms covering the original BoltWorks code and modifications. The same terms apply to the original sprite and game networks.

* The transformer and tokenizer in src/run.c, Windows support in src/win.c and src/win.h, and the forward pass adapted in src/forward.h come from [Andrej Karpathy’s llama2.c](https://github.com/karpathy/llama2.c/tree/350e04fe35433e6d2941dce5a1f53308f87058eb). See LICENCES/LICENSE-engine.txt. The Windows compatibility layer credits mman-win32. Changes include XP math and byte decoding fixes and a streamed 4-bit forward pass.
* Story weights and tokenizers come from [karpathy/tinyllamas](https://huggingface.co/karpathy/tinyllamas/tree/0bd21da7698eaf29a0d7de3992de8a46ef624add) and the llama2.c tokenizer assets. The model card lists MIT. TinyStories is the training dataset for the two story models. BoltWorks converted the 15M checkpoint into its own split format. Credit for the pretrained models remains with their authors.
* The executable statically links the MinGW-w64 runtime. See LICENCES/MINGW.TXT and LICENCES/COPYING.MinGW-w64-runtime.txt.

Keep the notices and licence files with redistributed copies. The links above document provenance. The binary works offline.

## Read-only executable inspector

The scanner in src/scan.c is adapted from [BoltWorks Mini REA XP](https://github.com/SirDizarm/BoltWorks-Local-AI/blob/32479ffaa83c70be2c0e4e7c1521a5f83ca3f195/legacy/minirea-xp.c), copyright 2026 Daniel Rydin and Llama Lite contributors, MIT. The full notice is in LICENCES/LICENSE-BoltWorks.txt. This build uses the header and string reader. It does not ship the separate third-party REA application, engine or libraries. See the [original project notes](https://github.com/SirDizarm/BoltWorks-Local-AI/blob/32479ffaa83c70be2c0e4e7c1521a5f83ca3f195/MINI-REA.md).
