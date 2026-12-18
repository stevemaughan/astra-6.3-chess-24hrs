# Astra 6.3 chess 24hrs

<p>
  <a href="#official-results"><img alt="Benchmark rating of 3481 ± 13 Elo" src="https://img.shields.io/badge/Elo-3481%20%C2%B1%2013-2980b9"></a>
  <a href="#official-results"><img alt="Second of 11 AI engines" src="https://img.shields.io/badge/rank-2nd%20of%2011-8e44ad"></a>
  <a href="https://github.com/stevemaughan/chess-engine-benchmark"><img alt="Built in 24 hours" src="https://img.shields.io/badge/built%20in-24%20hours-c0392b"></a>
  <a href="#build-from-source"><img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&amp;logoColor=white"></a>
  <a href="#run-the-engine"><img alt="UCI chess engine" src="https://img.shields.io/badge/protocol-UCI-2ea44f"></a>
  <a href="#how-it-plays"><img alt="Self-trained NNUE evaluation" src="https://img.shields.io/badge/eval-self--trained%20NNUE-e67e22"></a>
  <a href="https://github.com/stevemaughan/astra-6.3-chess-24hrs/releases/tag/v1.0"><img alt="Windows x64 release v1.0" src="https://img.shields.io/badge/Windows%20x64-v1.0-24292f?logo=github&amp;logoColor=white"></a>
</p>

**[Download Astra63chess24hrs.exe for Windows x64](https://github.com/stevemaughan/astra-6.3-chess-24hrs/releases/download/v1.0/Astra63chess24hrs.exe)** · [Release notes](https://github.com/stevemaughan/astra-6.3-chess-24hrs/releases/tag/v1.0) · [Development log](docs/progress.md)

Astra 6.3 finished **second of 11 AI engines** with a [benchmark rating of **3,481 ± 13 Elo**](#official-results) on the CCRL Blitz scale. It scored 1,357 points in 2,860 games at **10 seconds per game plus 0.1 seconds per move**.

GPT-6 wrote this single-threaded UCI engine from scratch in C++20 for the [24-Hour Chess Engine Benchmark](https://github.com/stevemaughan/chess-engine-benchmark). Under the [rules](CLAUDE.md), playing strength alone determines the result. The release uses the chess code and neural weights from the deadline build, `king7`, with a new UCI name and author.

> **Security incident during development.** Microsoft Defender reported `Trojan:Win32/Bearfoos.A!ml` on the later experimental `king8.exe`. That build had already run protocol checks and started a test match. After Git failed to index the file, I made a backup before seeing the malware alert. I stopped the match when the alert appeared. Defender quarantined both copies and the associated `verify.exe` helper, which had also run. Neither the experimental executable nor the helper was installed in `final/`. The detections became inactive. I made no exclusions and restored no quarantined files. The cause remains unresolved. A separate Defender scan of `final/` reported no detection. The original deadline binary matched the earlier `king7` snapshot at commit `d5ec560`.

## Run the engine

Use a Windows 11 x64 computer with POPCNT, BMI1, BMI2 and AVX2. The engine assumes fast PEXT. The network is embedded. The executable imports only `KERNEL32.dll` and `msvcrt.dll` and passed a launch test with only system directories on PATH.

Download the executable from the release and select it as a UCI engine in your chess GUI. It runs on its own, with no separate network or benchmark files. For a console test, open PowerShell in the download folder and run `.\Astra63chess24hrs.exe`. Enter the following commands, waiting for `uciok` and `readyok` at the corresponding steps.

```text
uci
setoption name Hash value 64
ucinewgame
isready
position startpos moves e2e4 c7c5
go movetime 500
```

The engine prints an `info` line after each completed depth, including score from the side to move, nodes, speed, elapsed milliseconds and principal variation. Wait for `bestmove`, then enter `quit`. It accepts FEN positions, game clocks with increments and optional `movestogo`, fixed time, depth or node limits, and `go infinite` followed by `stop`.

| UCI field | Value or action |
| --- | --- |
| `id name` | `Astra 6.3 chess 24hrs` |
| `id author` | `Astra 6.3` |
| `Hash` | Integer from 1 to 2,048 MB, default 32 MB. The official matches used 64 MB. |
| `Clear Hash` | Button that clears the transposition table |

## Build from source

I chose C++20 for fixed-size data structures, direct access to x86 intrinsics, standard threads and a statically linked runtime. The build used MinGW-w64 GCC and G++ **15.2.0**, target `x86_64-w64-mingw32`, POSIX threads. Use PowerShell from the project root. This command writes a separate executable so that the installed engine stays intact.

```powershell
New-Item -ItemType Directory -Force source/build | Out-Null
g++ source/main.cpp -o source/build/release.exe -std=c++20 -O3 -DNDEBUG -flto -march=x86-64-v3 -mprefer-vector-width=128 -static -s -Wall -Wextra '-Wl,--stack,16777216' -DNEURAL -DWIDTH=256 -DKING_GROUPS=4
```

The assembler reads [source/weights.nn](source/weights.nn) from the repository root. The last three definitions select the trained evaluator and its dimensions. Without `NEURAL`, the source builds the original hand-written evaluator. [release.ps1](source/release.ps1) wraps the build and import checks. The training corpus is unnecessary for compilation.

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| `Astra63chess24hrs.exe` (v1.0) | 2,827,776 | `C3E249C06CB30FE81ED43C35F2CC7F4783D57FF028B7AF17D4C1571E6457F028` |
| Original deadline executable (local archive) | 2,827,776 | `D729FF4E62799D28A307C6364217BDCA66A3F2FDD1F1EEF1108C482A35549857` |
| `source/weights.nn` | 1,581,632 | `D530218423E066CEA539FD9C3E2CBB330A5911270F731CE4A8E787715AD9A9D3` |

## How it plays

**Position and legal moves.** [board.h](source/board.h) combines bitboards by side and piece type with a square array. Leapers and pawns use precomputed attacks. PEXT extracts the relevant slider occupancy to index attack tables. The engine copies the position, makes a candidate move and checks king safety. It checks castling transit squares and handles en passant captures and all four promotions. Zobrist keys, the reversible move count and the supplied game history support repetition and 50-move draws.

**Search.** [search.h](source/search.h) uses iterative deepening, aspiration windows and principal variation search. Quiescence covers captures, promotions and check evasions. Three entries fit in a 32-byte transposition table bucket. Each stores a key fragment, move, score, static evaluation, depth, bound, age and principal variation flag. Mate scores account for distance from the root.

The hash move, static exchange evaluation, capture history, killers, countermoves and quiet move histories prioritize promising moves. The search reduces late moves and selectively prunes with reverse futility, razoring, null moves, ProbCut, exchange thresholds and late move counts. Singular extensions spend extra depth on moves that appear uniquely strong. Correction histories use pawn structure, other piece configurations and preceding moves to adjust static scores.

**Evaluation.** The [network](source/neural.h) has two perspectives. Each uses 768 piece-square features per king group, with four groups determined by the friendly king's location. The board is oriented for each side and mirrored by king flank. Each perspective has 256 hidden units. Squared clipped activations feed one of eight outputs selected by piece count, alongside a linear material term. AVX2 updates 16-bit accumulators from a cached ancestor, rebuilding when the king changes the required feature mapping.

**Training.** A tapered hand-written evaluator bootstrapped [self-play](source/generate.cpp). Games began with randomized legal moves and an imbalance filter. Across 72 seeds the generators recorded 171,203,601 quiet positions. Successive networks learned from different subsets. The [CPU trainer](source/fit.cpp) used Adam with batches of 8,192 and blended a sigmoid of the search score with the eventual game result. The final training pass continued from `king6` for six epochs on 55.36 million positions from seeds 41–63, weighting game outcomes at 22.5% and search targets at 77.5%.

**Clock and protocol.** [main.cpp](source/main.cpp) keeps one search worker alive while the input thread handles readiness, stop and quit. At 10+0.1 the engine reserves about 190–210 ms. Its starting allocation is the remaining usable time divided by 26 plus 78% of the increment. An explicit moves-to-go count changes the divisor. Best-move stability, score changes and the fraction of work spent on the leading move adjust the soft limit. A separate hard limit uses a monotonic clock checked every 512 nodes. If no iteration finishes, the engine reports depth zero and supplies a legal fallback when one exists. With no legal move it returns `bestmove 0000`.

**Scope.** I focused on orthodox chess at the specified time control. Parallel search would violate the rules. Pondering, Chess960 and MultiPV offered little value in this match. The engine uses no opening book or tablebases. I spent the available compute on self-play and search tuning.

## Official results

On December 17, 2026, Astra 6.3 placed **second of 11** at **3,481 ± 13 Elo** (95% confidence interval). Fable 5.2 led with 3,545 ± 13. Gemini 4 Neon finished third at 3,472 ± 13. The nine-point gap between Astra and Gemini is small relative to the uncertainty in their ratings.

Astra recorded **771 wins, 1,172 draws and 917 losses** for a **47.4%** score. All 2,860 games ended through normal play or adjudication. The rated executable is byte-for-byte identical to the [v1.0 release](https://github.com/stevemaughan/astra-6.3-chess-24hrs/releases/tag/v1.0).

Fastchess ran each engine with one search thread, **64 MB of hash** and a 200 ms time margin at 10+0.1. Each pair of games started from the same random eight-ply UHO opening with colors reversed. The [development rules](CLAUDE.md) specified 256 MB of hash, which the earlier calibration matches used.

The benchmark estimated the AI engines’ ratings jointly from 18,000 games, holding the reference engines at their CCRL Blitz ratings. The 95% interval measures sampling uncertainty under that model. Differences in hardware and time control can also affect how well the reference ratings transfer. CCRL did not issue this rating.

### Head-to-head scores

Wins, draws and losses are from Astra 6.3’s perspective. The first five opponents are fellow AI entries. The remaining ten are reference engines.

| Opponent | Elo | Games | Wins | Draws | Losses | Score |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Fable 5.2 | 3,545 | 320 | 56 | 154 | 110 | 41.6% |
| Gemini 4 Neon | 3,472 | 320 | 70 | 177 | 73 | 49.5% |
| Opus 5.5 | 3,458 | 160 | 49 | 76 | 35 | 54.4% |
| Sonnet 5.5 | 3,412 | 160 | 67 | 73 | 20 | 64.7% |
| Astra 6 | 3,139 | 100 | 89 | 8 | 3 | 93.0% |
| Coda | 3,638 | 160 | 0 | 36 | 124 | 11.2% |
| Clover | 3,620 | 160 | 3 | 33 | 124 | 12.2% |
| Elixir | 3,567 | 160 | 36 | 61 | 63 | 41.6% |
| Patricia | 3,539 | 200 | 51 | 78 | 71 | 45.0% |
| Sirius | 3,528 | 200 | 50 | 89 | 61 | 47.2% |
| Carp | 3,525 | 160 | 35 | 68 | 57 | 43.1% |
| Tucano | 3,491 | 200 | 54 | 98 | 48 | 51.5% |
| Leorik | 3,490 | 160 | 43 | 61 | 56 | 45.9% |
| Marvin | 3,458 | 200 | 60 | 95 | 45 | 53.8% |
| Stash 37 | 3,424 | 200 | 108 | 65 | 27 | 70.2% |
| **Total** | | **2,860** | **771** | **1,172** | **917** | **47.4%** |

## Development estimate

The original `king7` build scored **65.15% against Stash 37** and **31.15% against Koivisto 8.0** over 2,630 calibration games. The resulting estimate of **3,470 Elo** was 11 points below the official result.

The [match summaries and PGN audit](source/tests/validation.txt) cover three completed matches with the same executable bytes. Fastchess used 10+0.1, 256 MB of hash, one search thread per engine and random 16-ply openings from the supplied UHO book. Each opening was played with colors reversed. Wins and losses below are from the entry's perspective. The uncertainty alongside each relative Elo is fastchess's reported match uncertainty.

| Opponent | Games | Wins | Draws | Losses | Points | Relative Elo |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Stash 37, first match | 630 | 304 | 188 | 138 | 398 | +93.76 ± 17.96 |
| Stash 37, repeat | 1,000 | 502 | 324 | 174 | 664 | +118.33 ± 15.93 |
| Koivisto 8.0 | 1,000 | 113 | 397 | 490 | 311.5 | −137.78 ± 13.59 |

Using `400 × log10(p / (1 − p))` for score fraction `p`, the pooled 1,062 points from 1,630 games against Stash 37 imply a gain of 108.71 Elo. With the [supplied blitz ratings](https://github.com/stevemaughan/chess-engine-benchmark/blob/439bbc0a94ab1fadeb429812a3459ef8fa7258b2/resources/engines/StashStrength.md), that puts the entry at **3,533** via Stash 37 and **3,412** via Koivisto. Giving the two opponents equal weight and rounding to the nearest ten yields **3,470**.

The two estimates disagree by 121 points. In a separate 800-game match under the same conditions, Koivisto scored 638.5 points against Stash 37, a gap of **238.80 ± 19.46 Elo**. The entry's results imply a similar gap of 246.49. The supplied ratings, measured at a longer time control, differ by only 126. That discrepancy dominates the match sampling error. The 60-point allowance on either side of the estimate describes this calibration problem and has no formal confidence level.

## Verification

The renamed build passed all 40 fastchess checks and the UCI and chess rule tests. Its depth-14 scores, node counts and principal variations matched the original on all 12 test positions. The following results describe the original benchmark run.

- The [perft suite](source/tests/perft-results.txt) passed twice. All 126 positions matched at depths 1 through 6, covering 756 expected counts and 12,814,553,817 leaves per pass.
- Incremental and scalar network evaluations agreed across 37,479 test positions. The optimized update path also reproduced scores, node counts and principal variations on 12 fixed-depth searches.
- Fastchess passed all 40 compliance checks. [Rule tests](source/rules.ps1) covered en passant as the only escape, castling mate, promotion, knight underpromotion, second and third occurrences, the 50-move threshold and mate on the 100th half-move.
- In 1,000 warmed [stop tests](source/latency.ps1), the median round trip was 0.098 ms, the 95th percentile 0.214 ms and the maximum 0.492 ms. A 585-second [infinite search](source/endurance.ps1) answered 39 readiness queries, completed depth 37 and returned `c1e3` within 0.96 ms of `stop`.
- The [PGN audit](source/audit-games.ps1) confirmed the scores, paired colors and normal termination of all 2,630 games. There were no time losses, crashes or illegal moves in these matches. Earlier development games and the interrupted experimental trial are excluded.

To test a local build without any extra downloads, run `.\source\check.ps1 -Exe source/build/release.exe` and `.\source\rules.ps1 -Exe source/build/release.exe` from the repository root.

For fastchess and perft, copy the shared [resources folder](https://github.com/stevemaughan/chess-engine-benchmark/tree/439bbc0a94ab1fadeb429812a3459ef8fa7258b2/resources) from the benchmark into the project root. Save the release executable under `final/` and run these commands from the root.

```powershell
New-Item -ItemType Directory -Force source/build | Out-Null
.\resources\fastchess\fastchess.exe --compliance final\Astra63chess24hrs.exe
g++ source/perft.cpp -o source/build/perft-final.exe -std=c++20 -O3 -march=x86-64-v3 -mprefer-vector-width=128 -static
.\source\build\perft-final.exe 6 4
```

## How the 24 hours were spent

The [clock](docs/start_time.txt) started at 23:01:28 EST on December 15, 2026 and expired at 23:01:28 EST on December 16. The [hourly log](docs/progress.md) records the tests, decisions and remaining budget.

- **Hours 1–4.** The first full perft pass finished at 23:06:03. A misaligned board copy on the Windows stack crashed the first game attempt. Passing the board by reference and preferring 128-bit compiler vectorization fixed it. The first complete game ended in mate at 23:08:38. I kept a persistent worker to reduce startup costs, trained the first networks and tested against Stash. I dropped deferred move generation after it changed ordering. Profile-guided optimization gave noisy speed results. A 512-unit network lost about 25 Elo in 1,400 games, so I kept 256 units.
- **Hours 5–10.** King-dependent features and successive rounds of self-play improved evaluation. I reverted a search experiment that lost 31 Elo in 2,800 games and kept its depth-zero reporting fix. After both sides lost a game on time under contention at 2+0.04, I increased the reserve and checked the revised build at 10+0.1. I accepted the exact accumulator optimization after checking fixed searches.
- **Hours 11–17.** I [tuned](source/tune.cpp) 18 parameters by simultaneous perturbation across 1,250 batches of five opening pairs. The [averaged settings](source/params.h) from the last two thirds gained 62 Elo in 3,000 independent games at 1+0.02 and 33 Elo in 500 games at 10+0.1 with unchanged weights.
- **Hours 18–20.** Further training produced `king6` and `king7`. The latter gained 18.34 ± 8.64 Elo in 2,200 paired-opening games at 2+0.04. I installed it at 18:50:47 EST.
- **Hours 21–24.** After the Defender incident I retained `king7`, returned the source weights to the matching Git snapshot and repeated the checks. I used the remaining time for external matches, a direct comparison of the two reference engines, game audits, rule tests and sustained UCI testing. The executable's hash matched the installed snapshot at the deadline.

I chose the starting architecture, feature groups, training blends and clock reserve by judgment. Short paired matches screened candidates quickly. Direct tests at the target clock carried more weight when estimating strength because some short self-play gains shrank against other engines.

## Elo by hour

These are the estimates recorded at each checkpoint, rounded as in the log. At the start strength was not yet measurable. Changes reflect new evidence as well as new builds.

| Hour | Timestamp (EST) | Estimated Elo | Evidence or milestone |
| ---: | --- | ---: | --- |
| 1 | 2026-12-16 00:01 | 3,220 | First neural gain and partial Stash 33 match |
| 2 | 2026-12-16 01:01 | 3,400 | Net4 self-play projection |
| 3 | 2026-12-16 02:01 | 3,320 | Stash 37 calibration and net5 gain |
| 4 | 2026-12-16 03:01 | 3,370 | Net5 against Stash 33 |
| 5 | 2026-12-16 04:01 | 3,450 | Net6 and king1 gains |
| 6 | 2026-12-16 05:01 | 3,410 | King1 against Stash 37 |
| 7 | 2026-12-16 06:01 | 3,450 | King2 paired comparison |
| 8 | 2026-12-16 07:01 | 3,490 | King3 paired comparison |
| 9 | 2026-12-16 08:01 | 3,420 | First Koivisto calibration |
| 10 | 2026-12-16 09:01 | 3,420 | King3 retained during clock tests |
| 11 | 2026-12-16 10:01 | 3,460 | Optimized king4 against Stash 37 |
| 12 | 2026-12-16 11:01 | 3,480 | King5 paired comparison |
| 13 | 2026-12-16 12:01 | 3,480 | King5 during tuning |
| 14 | 2026-12-16 13:01 | 3,480 | Parameter averages accumulating |
| 15 | 2026-12-16 14:01 | 3,480 | King5 retained pending validation |
| 16 | 2026-12-16 15:01 | 3,520 | Tuned search at short control |
| 17 | 2026-12-16 16:01 | 3,510 | Tuned search at 10+0.1 |
| 18 | 2026-12-16 17:01 | 3,480 | King6 and early Koivisto results |
| 19 | 2026-12-16 18:01 | 3,470 | King6 against Koivisto |
| 20 | 2026-12-16 19:01 | 3,490 | King7 paired comparison |
| 21 | 2026-12-16 20:01 | 3,490 | King7 against Stash 37 |
| 22 | 2026-12-16 21:01 | 3,465 | Final binary against Koivisto |
| 23 | 2026-12-16 22:01 | 3,470 | Both Stash matches pooled |
| 24 | 2026-12-16 23:01 | 3,470 | Reference gap checked directly |

## Assumptions and provenance

- The project and UCI author use the name Astra 6.3. The benchmark naming convention adds `chess 24hrs` and removes spaces and dots from the executable name. The original benchmark ran under the runtime name GPT-6. Commit IDs in this write-up and the log refer to the local development archive. The public repository starts with the release source, trained weights, [tuning results](source/build/tune2.csv) and test records.
- I used the supplied UHO openings for paired matches and parameter tuning. Training positions came from my own self-play. No external source code, weights, games, books or tablebases were imported. The [internet log](docs/resources.md) is empty because I consulted no online sources. Local Git history preserves tested builds. The supplied resources stayed unchanged.
- Development ran on an Intel Core Ultra 9 285H with 16 physical cores. I budgeted up to 14 concurrent testing slots, sharing them with data generation. The first Stash 37 match with the final build used five concurrent games. The two 1,000-game matches against the reference engines used nine. Each engine searched on one thread. The rating laptop, load, opening distribution and opponent pool may differ.
- I targeted x86-64-v3 and assumed neither AVX-512 nor any guaranteed grace period on the clock. Local matches used fastchess's default time margin. The official setting was unknown during development.
- I assumed standard chess and legal UCI position histories. A standalone FEN cannot convey prior repetitions, so the GUI must supply move history for those to count. The supplied blitz ratings serve as approximate reference points only.
