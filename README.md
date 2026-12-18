# BoltWorks Retro AI

**A 797 MHz Intel Celeron running Windows XP generated 128 new tokens in 1.97 seconds with a 260K-parameter language model.** The computer reported 119.5 MiB of RAM and no SSE2. Inference ran locally on the CPU using x87 arithmetic, without CUDA, a GPU backend, Ollama, Python, .NET or a network connection.

Created by Daniel Rydin to find out what small neural networks can do on hardware people already own. Retro AI combines a native 32-bit Windows interface, local inference, a model packer and a handful of experiments. No account, installer or API key is required.

**[Download the ready-to-run ZIP](https://github.com/SirDizarm/BoltWorks-Retro-AI/releases/download/v0.1.1/BWRETRO.zip)** · [Release notes and checksum](https://github.com/SirDizarm/BoltWorks-Retro-AI/releases/tag/v0.1.1) · [Test results](docs/TESTS.md) · [Build from source](BUILDING.md)

![A red car and two green trees at sunset, rendered by Retro AI](docs/scene.png)

*Desktop example from the prompt “A red car and two green trees at sunset”.*

## Try it on an old PC

1. Download **BWRETRO.zip** on a current computer. Extract it and copy the entire **BWRETRO** folder to a USB stick.
2. On the old PC, copy the folder to a writable location such as C:\BWRETRO. Keep the computer offline. Leave the 15 files inside STORY15.
3. Run **RETRO.EXE**. Click **Edit story** or press F2, type a short opening in English, then click **Tiny story**. The first model is built into the EXE.
4. Try **Split story 15M** for the larger model. It is already packed. Use the hard drive for this test because repeated reads from an old USB stick can be slow.
5. Click **Output folder** to see results. Each story run saves a hardware report, prompt, continuation, timing log and HTML page. The model writes the continuation. The application supplies the HTML layout.

This is an experimental unsigned executable. The ZIP includes the runtime files. GitHub’s automatic source archives are for developers.

## What did the laptop actually do?

The physical test used Windows XP Professional 5.1 build 2600 with no service pack. About 32 MiB of RAM was available at the start of each story test.

| Laptop test | Observed result |
| --- | --- |
| Tiny story, English opening | 128 continuation tokens in 1.972 s of inference, 2.42 s overall |
| Tiny story, Swedish opening | 128 continuation tokens in 2.584 s of inference, 3.23 s overall |
| Story worker memory | 3.48 MiB peak working set in each run |
| Pixel art | Seven images saved in 0.41–0.82 s each. Four prompts had no recognized subject |
| Read-only file inspection | Parsed a 2,423,832-byte x86 EXE in 1.23 s |

The small model invented words, lost track of characters and switched to English after the Swedish opening. The speed applies to this tiny model and these prompts. A modern chatbot or general-purpose image generator would be a different workload. **The split 15M model and neural game passed desktop checks. Their performance on this Celeron is still unknown.**

## How it works

### Stories and the split-model experiment

The story runner adapts Andrej Karpathy’s llama2.c inference code and pretrained TinyStories models. It tokenizes the opening, runs transformer layers and samples a token at a time. The executable uses native C with x87 floating-point math. It does not use llama.cpp.

**Pack 15M file** accepts one specific TinyStories checkpoint. The packer encodes weight groups using 4-bit values and a floating-point scale. This lossy conversion reduces the original 60,816,028 bytes to 9,507,696 bytes. Splitting controls how much is read at a time.

The laptop checks all 15 files, then reuses a 720,000-byte buffer across eight vocabulary pieces and six transformer layers. A separate file holds normalization weights. Tokenizer data, context, the interface and Windows need more memory. The tradeoff is repeated disk access. The format is specific to this model. Arbitrary GGUF files are unsupported.

### Draw from text

Press **F3**, enter a short description, and click **Draw from text**. Try “A purple robot and a yellow cat at night” or “A blue castle in snow”.

![Purple robot and yellow cat](docs/robot.png)
![Blue castle in snow](docs/snow.png)

A small word parser selects up to four subjects in order. A neural decoder trained on 84 original procedural examples predicts a 32×32 sprite for each subject. Code supplies the palette, placement and background. The final 144×80 scene is enlarged four times for display. This is a limited pixel-art experiment.

Supported subjects include house, tree, flower, rocket, car, cat, rabbit, robot, boat, castle, fish and smiley. Try colors, small or big, two or three, night, sunset, sea and snow. Unknown words can be ignored. Use **flower** for a rose. Moon phases and race tracks are unsupported.

### Play or watch tic-tac-toe

Play as X or watch two neural players. A small network trained on reachable boards scores the squares. Game rules exclude occupied squares. The training script uses a minimax teacher. The runtime uses the trained weights.

### Inspect an older program

The read-only **Mini REA** tool helps with an early question when planning a port. What architecture, DLL dependencies and visible text does a program contain? Choose an EXE or DLL you have permission to inspect. Try RETRO.EXE itself with the keyword “Draw from text”. The reader checks headers and printable strings without launching the selected file. It cannot recover original source, port a program automatically or determine that a file is safe. This edition uses a conventional scanner with no AI interpretation.

## Share a test result

[Open an issue](https://github.com/SirDizarm/BoltWorks-Retro-AI/issues) with CPU, Windows version, RAM, test name, elapsed time and whether it worked. For story runs include the token count, inference time and worker peak memory. Please review results first and omit names, paths, registration details, private prompts and extracted program text.

## Licence

Original BoltWorks code and modifications use the [MIT licence](LICENSE). See [credits and third-party notices](NOTICES.md) for the pretrained models, engine, inspector and runtime.
