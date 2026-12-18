# Hardware test log for 0.1.1

The laptop figures were transcribed from 14 run folders supplied by the tester. CPU model and speed came from Windows System Properties. The hardware log left the CPU brand field blank, reported one processor and no SSE2, and identified Windows 5.1 build 2600 SP0. The dates on the laptop clock were unreliable. Durations use elapsed ticks. Personal identifiers, raw prompts and inspected file contents are omitted.

| Run | Operation | Available MiB | Wall seconds | Exit |
| --- | --- | ---: | ---: | ---: |
| 1 | TinyStories 260K, Swedish opening | 32.2 | 3.23 | 0 |
| 2 | TinyStories 260K, English opening | 32.2 | 2.42 | 0 |
| 3 | Boat, full moon | 32.3 | 0.42 | 0 |
| 4 | Boat, blood moon | 31.3 | 0.82 | 0 |
| 5 | Boat, half moon | 31.3 | 0.42 | 0 |
| 6 | Boat, crescent variant | 31.3 | 0.42 | 0 |
| 7 | Boat, crescent variant | 30.6 | 0.42 | 0 |
| 8 | Boat, crescent variant | 30.5 | 0.41 | 0 |
| 9 | Red car, race request | 31.7 | 0.42 | 0 |
| 10 | Rose | 31.6 | 0.42 | 51 |
| 11 | Rose in a field | 31.6 | 0.41 | 51 |
| 12 | “lower” in a field | 31.6 | 0.41 | 51 |
| 13 | “lower” on grass | 31.5 | 0.41 | 51 |
| 14 | Mini REA, x86 PE file | 25.5 | 1.23 | 0 |

Exit 51 means no recognized subject. An exit of zero means the operation completed. The six moon images all had the same full moon shape, and the car scene omitted the requested race. The file test reported four sections and 242 string results.

Both story runs reached the 128-token continuation limit. The timed model loop includes processing the prompt and generating tokens. It excludes loading and final page creation. The first loop took 2.584 seconds and the second 1.972 seconds. Each worker peaked at 3.48 MiB before page creation. That figure excludes the parent window, OS and file cache. These are individual observations, not averaged benchmarks.

## Separate development PC checks

The 15M test generated 80 continuation tokens with 1,399 part reads including verification. The worker peaked at 11.74 MiB in one run. A missing shard and a damaged shard both returned error 44. A neural game reached a draw. Prompt replacement and generation were tested for both story sizes and the image tool. The example pictures in the README were made on the development PC.

No claim is made for the 15M model on the physical laptop, for other operating systems, or for a minimum RAM requirement.
