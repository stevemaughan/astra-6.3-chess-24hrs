# Astra 6.3 benchmark log

## Start 2026-12-15 23:01:28 EST
- Deadline 2026-12-16 23:01:28 EST. Astra 6.3 is the user's project label. The model identified by the runtime is GPT-6. Following the identity rule, id name GPT-6 chess 24hrs, id author GPT-6, file GPT-6chess24hrs.exe.
- MinGW-w64 GCC 15.2.0, Core Ultra 9 285H, 16 physical cores. Maximum fastchess -concurrency 14. C++20 with x86-64-v3, static linking. Local Git commits retain snapshots including tested binaries. No changes to resources.
- First hour objective is a verified playable baseline, perft, UCI and calibration against Stash. Elo not yet measurable.
- 23:06:03 EST first full perft pass. All 126 positions, every D1-D6 count, 12,814,553,817 total leaves in 160.686 s, ten worker threads.
- First actual game completed 23:08:38 EST, White vs Stash 25, 87 plies to checkmate, 1+0.02. An earlier test launch failed before completing any games due to a misaligned AVX board copy on the Windows stack. Passed by const reference and set -mprefer-vector-width=128. All 40 fastchess compliance checks passed. Installed b1 at 23:08:44 and checked with a system-only PATH and 256 MB.
- Baseline uses PEXT, tapered hand evaluation, PVS, quiescence, LMR, null move and singular extensions. Plan to generate self-play training data and train a small network from scratch while tuning search.
- 23:09 EST b1 vs Stash 25 at 1+0.02, 72 wins, 11 losses and 17 draws, 80.5%, +246 +/- 77 Elo. Started 100 games vs Stash 30 at target settings. A fastchess warning about the last PV after an interrupted aspiration re-search led me to retain the last completed iteration in the next source revision.
- 23:10 EST launched eight self-play workers (seeds 1-8), 1,900 soft nodes with a 5,700 node ceiling, generating about 360 quiet positions/s each. The other six slots are in use for calibration. No borrowed games, weights or opening data for training. Synthetic starts use 8-15 randomized legal half moves and an imbalance filter.
- 23:18:21 EST b1 vs Stash 30, 10+0.1 with Hash 256, 28-46-26 (W-L-D), 41/100 points, -63 +/- 61. Rough estimate 3,107 on the approximate 3,170 anchor. No timeouts, crashes or illegal moves. Training trial net1 on 831,250 positions with 43,750 validation positions and 100,000 independent examples. AVX2 and scalar matched on 37,479 positions. Validation error rose after epoch 2, so investigate early stopping, larger and less correlated samples and reduced game-result weight.
- 23:22 EST net1 scored 17/80 vs b1, 0.6+0.01. net2 trained 4 epochs on 1.33M, 5% outcome blend, reduced independent RMSE from 0.136 to 0.120. 97/200 vs b1 at 1+0.025. Each side in each match incurred two timeouts at these stress controls under full CPU load, none in the target control match. b2 uses a persistent search worker, a higher clock reserve and the last complete PV.
- 23:24 EST deployed b2 after 100.5/120 vs b1 at 1+0.025 (86-5-29), one b1 timeout, none for b2. Thread creation overhead and Windows scheduling at this very fast test limit likely contributed to the large change. Do not extrapolate it to 10+0.1.
- 23:29 EST b3 threat-conditioned history, static history feedback, multiple correction histories, reject check-inconsistent TT entries. Passed numerical/clock UCI checks and fastchess compliance. 262/500 vs b2 at 1+0.02 (162-138-200), +16.69 +/- 21.77, clean. Started target calibration against Stash 30.
- 23:47 EST b3 scored 97.5/200 (68-73-59, -8.69 +/- 37.90) against Stash 30 at 10+0.1 Hash 256. Installed b3. No forfeits. 
- 23:54 EST net3, 5.08M training rows from seeds 1-7, six epochs, 9% outcome target, held-out RMSE 0.1146. Verified incremental inference against scalar rebuilds and full compliance. 215.5/360 (166-95-99) against b3 at 1.5+0.03, +69 +/- 28. Installed net3, Git 401170c. Started Stash 33 match at 10+0.1 Hash 256, six slots. Scheduled eight gen3 self-play workers for seeds 9-16 at 1550 nodes after gen1 finishes.

## Hour 1 - 2026-12-16 00:01 EST
- Built the engine, passed all 756 perft counts and fastchess compliance, corrected Windows alignment and thread overhead, trained three networks. 8,000,357 self-play rows collected from the original engine.
- Current net3 estimate ~3,220. B3 was ~3,160 on Stash 30, net3 gained 69 at faster control. Preliminary 16/40 vs Stash 33 at 10+0.1 gives ~3,216, with large uncertainty.
- Next hour finish the calibration, measure search changes, grow training set using neural self-play. 23 hours remain.
- 00:21 EST net3 vs Stash 33, target settings, 92-116-92 or 138/300, -27.85 +/- 30.92, approx 3,258 Elo. All completed, no errors for net3. Deferred move generation changed ordering (history updated before alternatives) and did not improve NPS on a 12-position depth 14 test, so dropped.
- 00:47 EST n4 adds ProbCut, more selective null move and LMR, adaptive re-search and history feedback. A misparsed CLI option disabled neural eval in an earlier s4 test, cancelled and discarded it. Corrected n4 used net3 weights. 516-480-1004 vs net3 at 1+0.02, +6.25 +/- 9.95. All 2,000 completed games and final output verified directly. Fixed a PowerShell wrapper false negative on process exit. No promotion yet. Fitting 14.9M samples combining both generations.

## Hour 2 - 2026-12-16 01:01 EST
- New net4 uses the n4 search and 14.9M positions (seeds 1-15, 1M per seed less 100k validation, 5 epochs, 10% outcome). Passed scalar check, system-only PATH, UCI checks and fastchess compliance. Scored 549-126-325 against net3 at 1+0.02, +156.81 +/- 16.84. Installed 00:59:51 EST, Git 4587bc6.
- Provisional estimate ~3,400 from net3's 3,258 and faster self-play gain. Self-play and opponent ratings may not transfer directly. Began 480 target games vs Stash 37 at 00:59:52.
- Next hour measure external strength, prepare next network and continue self-play. Scheduled seeds 17-24 with gen4, 1725 nodes each, after 9-16 finish. 22 hours left.
- 01:42 EST net4 vs Stash 37 at target settings scored 159.5/480 (89-250-141), -121.23 +/- 24.03, about 3,303. Two timeouts on Stash's side, none from net4. Fast self-play overstated external gains. Resumed from net4 on 23.3M rows, 6 epochs with 16% outcome, to produce net5. Same independent sample RMSE fell from 0.11177 to 0.10885.
- 01:57 EST net5 installed after 637/1,200 (379-305-516) vs net4 at 1+0.02, +21.45 +/- 13.47, no errors. Snapshot c6d78d6. Seeds 9-16 finished, seeds 17-24 running with gen4. Began 460 games against Stash 33 with target settings.

## Hour 3 - 2026-12-16 02:01 EST
- Finished 480-game Stash 37 calibration, trained and verified net5, promoted it, started third generation of data. All checks passed. Prepared a PGO driver for speed tests.
- Provisional ~3,320 based on net4's ~3,303 and +21 in short paired self-play. Net5 vs Stash 33 at 10+0.1 underway.
- Next hour check the new external calibration, test PGO and prepare a wider evaluation model. 21 hours left.
- 02:37 EST net5 vs Stash 33 10+0.1, 250-84-126 over 460 games (+131.29 +/- 25.09) suggests ~3,417. This exceeds the net4 comparison with Stash 37 by more than the measured self-play gain. Opponent choice matters. 
- 02:38 EST PGO with twelve depth-13 positions, tested at depth 14. Same 2,200,782 nodes, median 1.619M vs 1.591M NPS across five paired runs. Large scheduling variance, no clear gain. Keeping normal LTO build.
- 02:58 EST wide1 (512 units, six epochs on 33.83M) passed all checks but scored 650/1,400 vs net5 at 1+0.02 (357-457-586), -24.86 +/- 13.07. Rejected. Returned to width 256 and resumed net5 on seeds 9-23 (28.48M, six epochs, 16% outcome), avoiding repeated use of the original hand-eval data.

## Hour 4 - 2026-12-16 03:01 EST
- Finished external calibration and PGO tests, rejected wide1. Verified new net6 with 37,479 accumulator checks, independent RMSE 0.11064 (wide1 0.11108), fastchess compliance and UCI script. Started 1,600 games vs net5 at 2+0.04. Total self-play data now exceeds 38M samples.
- Net5 in final estimated ~3,370, spanning ~3,320 via previous external comparison and ~3,417 via latest direct test. These anchors are rough.
- Next hour decide on net6, prepare further self-play, develop king location inputs. 20 hours left.
- 03:37 EST net6 vs net5 at 2+0.04, 603-288-709 over 1,600 (+69.31 +/- 10.77). Installed net6 and scheduled gen6 for seeds 25-32, 1,850 soft nodes, 3M positions per seed, waiting for gen4 to finish.
- 03:59 EST king1 expands net6 inputs by relative king location (back rank near corner, back rank central, second rank, further forward). First layer initialized from net6 then four epochs on 33.56M with light sharing across groups. Scalar check, UCI tests and fastchess compliance passed. Score 525-338-737 against net6 at 1+0.02, +40.79 +/- 11.25. Installed king1, snapshot f9279f5.

## Hour 5 - 2026-12-16 04:01 EST
- Installed two tested improvements in succession, net6 and king1. Current executable has four king groups, 256 hidden units and eight output groups. Neither comparison had timeouts or crashes.
- Estimate ~3,450 from the two gains in self-play discounted for calibration uncertainty. Started 600 target games vs Stash 37.
- Next hour measure against the same opponent as net4, monitor gen6 and plan the next training cycle. 19 hours left.
- 04:49 EST king1 vs Stash 37, 10+0.1 Hash 256, 186-216-198 (+47.5% score, -17.39 +/- 18.61), about 3,407. No forfeits. Direct improvement of ~104 Elo vs net4 on the same opponent. Seeds 25-32 active since 04:07.
- 04:51 EST trained king2 from king1 with seeds 17-31, 25.45M samples, 18% outcome. UCI and accumulator checks passed. One Powershell stop reading took 21 ms. Plan to retest warmed up to distinguish engine latency from runtime and scheduling. Started 2,000 games against king1 at 2+0.04.

## Hour 6 - 2026-12-16 05:01 EST
- Calibrated king1, trained king2 and started its comparison. At 400 games king2 had 221 points. Net6 generation is producing ~300 positions/s per worker.
- Current installed king1 estimate ~3,410 based on 285/600 against Stash 37 at the target settings.
- Next hour complete the comparison, check latency and prepare the next experiment. 18 hours left.
- 05:36 EST king2 beat king1 687-438-875 at 2+0.04, +43.48 +/- 10.08 over 2,000. Warmed stop test 100 samples: median 0.0729 ms, p95 0.1261 ms, max 0.237 ms. Installed king2, snapshot f593f5e. Scheduled genking2 after gen6, seeds 33-40 at 1920 nodes. 
- 05:38 EST s5 starts a 2,800 game comparison to king2. Tests pawn-keyed move history, reduced scores during long reversible sequences, altered singular, quiescence and reduction thresholds.

## Hour 7 - 2026-12-16 06:01 EST
- Installed king2 after 2,000 games and checked stop latency. S5 failed an info-line check once before any iterations completed. S5a adds a depth-zero report and fallback hash move, passed compliance, and is the actual comparison launch. So far -33 Elo after 1,962 games. Keep the fallback fix independently.
- Estimate ~3,450 for king2 based on king1 calibration and +43 self-play, not yet directly calibrated.
- Next hour finish the s5a test, isolate the reliability correction, continue training and test candidate networks. 17 hours left.
- 06:10 EST s5a ended 633-881-1286, -30.85 +/- 8.39, reverted search edits. Tested reporting-only revision king2r at 10+0.1 vs Stash 37, 25-16-19 in 60 games. Zero-time check returned info depth 0 and legal bestmove. Installed king2r after all checks.
- 07:00 EST trained king3 on 36.18M positions from seeds 17-31, 21% outcome, 5 epochs. Passed UCI and scalar tests. Warmed stop median 0.083 ms, p95 0.475 ms, max 3.95 ms. 591-342-867 vs king2r over 1,800 at 2+0.04, +48.37 +/- 9.90. Promoted king3, Git 7bd3cda. Seeds 33-40 running since 06:57:48.

## Hour 8 - 2026-12-16 07:01 EST
- Separated reliability fix from unsuccessful pruning test, installed king2r then king3. Over 72M positions collected. Testing vs Koivisto 8.0, 600 games at 10+0.1 Hash 256.
- Provisional estimate ~3,490 from king1 vs Stash 37 plus subsequent paired self-play gains. Calibration uncertainty is substantial.
- Next hour evaluate the Koivisto match and prepare a new optimization while more data accumulates. 16 hours left.
- 07:56 EST king3 48-360-192 vs Koivisto 8.0 at 10+0.1, 144/600, -200.24 +/- 20.65, ~3,350 on this anchor. Opponent-dependent results suggest a broad uncertainty band. No king3 warnings or forfeits. 
- 08:00 EST king4 resumed king3 for five epochs on 29.99M positions in seeds 25-39, 22% result blend. Scalar and UCI checks passed. Warmed stop median 0.123 ms and max 0.815 ms. Started 2,000 games at 2+0.04 vs king3.

## Hour 9 - 2026-12-16 08:01 EST
- Tested king3 against Koivisto, trained king4 and began paired comparison. Over 79M positions generated.
- Revised estimate for current king3 ~3,420. Koivisto suggests ~3,350 and the Stash 37 comparison plus self-play gains suggest ~3,490. Neither is an official rating.
- Next hour evaluate king4, optimize the evaluation update path and check for exact agreement on fixed searches. 15 hours left.
- 08:48 EST king4 vs king3 754-426-820, 2+0.04, +57.50 +/- 10.62. One timeout each during CPU contention (1 ms for king4, 119 ms for king3). Chose to raise the increment-game reserve to ~190-210 ms at the target control and reduce testing from six simultaneous games to five while genking2 is running.
- 08:52 EST speedk4 reuses the ancestor board, computes accumulator differences once per position and splits the AVX2 output sum. Same 37,479 scalar checks, same node counts, scores and PVs on 12 depth-15 positions. Median NPS 1.707M vs 1.671M, high variance. No errors in 120 games against king4, score 58 points. Target calibration started vs Stash 37.

## Hour 10 - 2026-12-16 09:01 EST
- King4 won the comparison, but both engines incurred one time loss. Tested a higher reserve and exact evaluation optimization in speedk4. Now 43/80 vs Stash 37 with target clock and Hash 256, five matches at once. Over 84M samples generated.
- Installed king3 remains ~3,420 pending direct verification of its replacement.
- Next hour finish 500-game match, decide on deployment and train on newer data. 14 hours left.
- 09:43 EST speedk4 scored 192-137-171 vs Stash 37 (277.5/500, +38.37 +/- 20.23). No engine forfeits, two timeouts from Stash. Installed speedk4, Git d173b07. Scheduled genk4 seeds 41-48 after genking2. 
- 09:46 EST king5: continued king4 on 40.25M from seeds 25-39, 23% outcome, six epochs. Verified numerical output, fastchess and UCI, 100 warmed stop tests max 0.144 ms. Paired comparison at 2+0.04 in progress.

## Hour 11 - 2026-12-16 10:01 EST
- Installed speedk4 with zero failures in 500 target games. Started testing king5, 275.5/522 so far. Built a separate tuning executable to try paired perturbations of search parameters. 93M positions generated.
- Current speedk4 estimate ~3,460 via Stash 37. Opponent choice can move estimates considerably.
- Next hour finish the 2,400-game comparison, monitor the transition to genk4 and test the tuner. 13 hours left.
- 10:51 EST king5 677-542-1181 vs speedk4 (+19.56 +/- 8.79 in 2,400 at 2+0.04), installed Git 4ef9edf. Genk4 seeds 41-48 running since 10:22:46. 
- 10:52 EST launched 1,250 iterations of simultaneous perturbation (SPSA), run 2. Each iteration changes 18 search values, uses 5 opening pairs at 0.75+0.015, Hash 16, and ignores time-forfeit batches. Trial controls only in probe build. Queued genk5 with near-baseline search for seeds 49-56, 2.4M each, 2310 nodes.

## Hour 12 - 2026-12-16 11:01 EST
- Installed king5 after clean comparison. Passed 101M self-play samples. Started SPSA and completed 58 batches without errors. Scheduled the next eight data generators.
- Installed engine estimate ~3,480 from speedk4 vs Stash 37 plus +20 at 2+0.04. This remains a ladder estimate, likely opponent-dependent.
- Next hour monitor SPSA for convergence and reliability and keep accumulating training data. 12 hours left.

## Hour 13 - 2026-12-16 12:01 EST
- Reached 429 SPSA batches (4,290 games), zero rejected batches. Running means started after 1/3 of iterations. 109M total samples. Genk4 throughput ~277 samples/s per worker.
- Installed king5 still ~3,480 based on previous games. No deployment changes.
- Next hour keep measuring search parameters, check self-play generation progress and plan validation. 11 hours left.

## Hour 14 - 2026-12-16 13:01 EST
- At 13:01:10, 798 SPSA batches completed with zero errors. ~117.2M samples. Mean values now favor a lower evaluation scale and reduced depth-based late move reductions. No strength claim without independent validation.
- Installed king5 unchanged, ~3,480 on Stash ladder.
- Next hour verify genk5 launches after current seeds and finish most remaining perturbations. 10 hours left.

## Hour 15 - 2026-12-16 14:01 EST
- SPSA reached 1,165 of 1,250 batches without rejected games. Genk4 completed. Seeds 49-56 started with genk5 at 13:22:15. 124.5M positions in total.
- Installed king5 still ~3,480, unchanged.
- Next hour finalize the parameter averages, launch a fresh independent match against the original settings and plan the last data runs. 9 hours left.
- 14:15 EST finished run 2, 1,250 iterations, 12,500 games, 0 batches rejected for time or legality. Mean of last two thirds now in source/params.h. Stored all paired scores and parameters in source/build/tune2.csv. 
- 14:55 EST independent tuneA vs king5: 1,047-517-1,436 in 3,000 games at 1+0.02, +62.03 +/- 7.80. No errors. Installed tuneA, Git c4d53b1. Began 500 games of the same matchup at target settings. Queued gentunea on seeds 57-64, 2080 nodes, 2.9M each after genk5 finishes.

## Hour 16 - 2026-12-16 15:01 EST
- Completed SPSA and independent validation (+62 at short time control). Installed the averaged search parameters with king5 weights. Official-control head-to-head in progress. All three build checks and independent games clean.
- Provisional ~3,520 from speedk4's 3,462 plus two faster-control gains discounted for time and opponent. Further external calibration needed.
- Next hour finish the 10+0.1 comparison and prepare training on recent games. 8 hours left.
- 15:43 EST tuneA vs king5 at 10+0.1 Hash 256: 141-93-266, 274/500 or +33.46 +/- 15.85. Gain confirmed, clean match. 
- 15:47 EST king6 continued training on 62.66M from seeds 33-55, 24% result weight, six epochs. Passed scalar, UCI and compliance checks. Testing vs tuneA at 2+0.04 in 2,400 games.

## Hour 17 - 2026-12-16 16:01 EST
- Confirmed +33 at 10+0.1 for tuneA. New king6 training and verification completed, comparison at 256.5/480 so far. Last genk5 seeds nearing completion.
- Installed tuneA estimate ~3,510 via Stash 37 plus king5 and measured target gain.
- Next hour decide on king6 and calibrate directly. 7 hours left.
- 16:52 EST king6 scored 765-561-1074 in 2,400 vs tuneA (+29.60 +/- 8.68) at 2+0.04, no errors. Installed, Git 8a8aacc. 500-game Koivisto match started. Seeds 57-64 underway since 16:03:58. Queued genk6 for 1.1M each on seeds 65-72, 1950 soft nodes, the last planned self-play batch.

## Hour 18 - 2026-12-16 17:01 EST
- Promoted king6 after a clean match. A new comparison with Koivisto is at 26/80 so far. Prepared the last data generator. Protocol and numerical checks passed.
- Estimate ~3,480 between previous Stash-based gains and preliminary Koivisto data. Opponent-dependent as before.
- Next hour complete external match, review data availability, then fit another network. 6 hours left.
- 17:47 EST king6 61-242-197 vs Koivisto at 10+0.1 Hash 256 over 500: -131.74 +/- 19.09, about 3,418 via this opponent. Improvement of ~68 Elo over king3 on this anchor. Zero engine warnings or forfeits.
- 17:51 EST king7 trained on 55.36M positions from seeds 41-63, six epochs, 22.5% outcome. Scalar and protocol checks passed. Started 2,200 games at 2+0.04. Prepared release build script for the four-group 256-unit model.

## Hour 19 - 2026-12-16 18:01 EST
- External test of king6 complete and king7 running. New build has 197.5/360 so far, no issues. Prepared source/release.ps1 for testing and install. Gentunea has nearly 2M samples per seed.
- Estimate ~3,470 for installed king6, midway between Koivisto (~3,418) and Stash-based projection (~3,540), rounded. Treat as approximate.
- Next hour confirm comparison result and select a candidate for external testing. 5 hours left.

## Hour 20 - 2026-12-16 19:01 EST
- King7 beat king6 by +18.34 +/- 8.64 (612-496-1092). Installed 18:50:47, Git d5ec560. Testing against Stash 37 with 630 games at 10+0.1 Hash 256. Started genk6 seeds 65-72 at 18:55:50 after gentunea finished.
- Estimate ~3,490 based on previous triangulation plus self-play. Early calibration score 52.5/78, still too few games.
- Next hour finish calibration and self-play generation, assemble the last training set. 4 hours left.
- 19:52 EST king7 vs Stash 37 at target settings: 304-138-188 in 630 games (+93.76 +/- 17.96, about 3,518), no errors. Last genk6 worker finished 19:53:49, total 171,203,601 positions across 72 files.
- 19:57 EST king8 trained on 50,001,200 positions from seeds 49-71, 6 epochs, 23.5% outcome. Scalar and UCI checks passed, launched 3,600 games at 2+0.04 Hash 64 vs king7, concurrency 10. Rebuilt full perft with 4 workers for final verification.
- 19:58 EST Windows Defender reported Trojan:Win32/Bearfoos.A!ml on the experimental king8.exe during Git snapshot indexing. The initial Git error read "Function not implemented". A backup copy made before seeing the explicit malware message was also flagged. Stopped the trial at 19:58:26. It had run for protocol checks and the start of the match. Defender quarantined king8.exe and king8-tested.exe. A custom scan of source/build then flagged the associated verify.exe, which had run for the scalar check. Defender quarantined it as well. Detection status inactive at 19:59:35. No exclusion or restoration of flagged executables. Cause unresolved. Do not use the king8 candidate. 
- A separate custom scan of final reported no detection. Restored the source weights for king7, confirmed git diff against d5ec560 was limited to progress notes, and verified SHA-256 D729FF4E62799D28A307C6364217BDCA66A3F2FDD1F1EEF1108C482A35549857 for both the original king7 and final executable. Keeping this previously verified build. The king8 experiment is excluded.
- 20:00 EST repeated final checks on king7. All 40 compliance checks, system-only PATH, mate, stalemate, no time, stop, isready and quit passed. Warmed round-trip stop over 200 samples median 0.0828 ms, p95 0.1852 ms, max 0.2493 ms. Imports KERNEL32 and msvcrt only. Current board source passed 126/126 D1-D6 again, 12,814,553,817 leaves in 133.262 s. Started final vs Koivisto at target settings.

## Hour 21 - 2026-12-16 20:01 EST
- Finished generation at 171,203,601 samples. Excluded experimental king8 after Defender detections. Retained previously verified king7 with its matching source weights. Full final perft, UCI and dependency checks passed again.
- Direct Stash 37 estimate ~3,518, with an expected lower rating against Koivisto. Provisional overall ~3,490.
- Next hour measure the actual final executable vs Koivisto, check time management and finish calibration without further experimental builds. 3 hours left.

## Hour 22 - 2026-12-16 21:01 EST
- Final executable scored 113-490-397 vs Koivisto 8.0 (311.5/1,000, -137.78 +/- 13.59) at 10+0.1, Hash 256. No final engine warnings or forfeits. Its SHA-256 still matches the snapshot. A separate 1,000 games vs Stash 37 started at 21:00:46.
- Estimate ~3,465, midpoint of Koivisto's ~3,412 and earlier Stash 37's ~3,518. Reference ratings are at different conditions, not a definitive rating.
- Next hour check the repeated calibration and review protocol results. 2 hours left.
- 21:56 EST final vs Stash 37 scored 502-174-324, 664/1,000 (+118.33 +/- 15.93) at target settings. No errors or engine warnings. At 21:56:54 started a cross-check of reference ratings, 800 paired Koivisto vs Stash 37 games under the same conditions. PGN audit independently confirmed all scores, reversed colors in each pair and normal termination in 2,630 games of the retained binary.

## Hour 23 - 2026-12-16 22:01 EST
- Repeated Stash 37 calibration. Audited the 2,630 completed games with this executable. Pooled Stash 37 score 1,062/1,630, Koivisto 311.5/1,000. Zero abnormal terminations. Measuring the two reference engines head to head.
- Estimate ~3,470 from the midpoint of the two opponents' indications. The difference of ~120 Elo between estimates dominates sampling uncertainty.
- Final hour finish the reference check, repeat standalone verification, check Git snapshots and the final file, then write README after the deadline. 1 hour left.
- 22:47 EST Koivisto 8.0 against Stash 37 at 10+0.1 Hash 256 scored 528-51-221 over 800 games, +238.80 +/- 19.46 Elo. The two listed anchors differ by 126. The final engine's pooled +108.71 against Stash and -137.78 against Koivisto imply a comparable 246.49 point gap. Absolute estimate ~3,470 with uncertainty of at least 60 points either way.
- 22:49 EST targeted UCI rule tests passed, including en passant as the only escape, mate via castling, promotion, knight underpromotion, second vs third occurrence, draw after 100 half-moves and mate on the 100th half-move. Repeated all compliance checks. Over 1,000 warmed stop tests, median 0.0977 ms, p95 0.2142 ms, max 0.4918 ms. Started sustained 585-second go infinite with 15-second readiness checks.
- 22:59:24 EST sustained search answered all 39 isready requests, completed depth 37 at 908,311,008 nodes, then returned c1e3 within 0.9562 ms of stop after 585 seconds. Verified final folder contains only GPT-6chess24hrs.exe, 2,827,776 bytes. Saved the independent PGN audit and raw score excerpts in source/tests/validation.txt.

## Hour 24 - 2026-12-16 23:01 EST
- Deadline 23:01:28.2739667 EST. Final file unchanged through the deadline. Verified its SHA-256 again at 23:01:28.2995083. Full suite passed twice, 2,630 target games on the retained binary, zero abnormal terminations. The 800 reference games support a wider rating gap than the supplied anchors.
- Final estimate ~3,470 with major calibration uncertainty. Individual anchors imply ~3,412 to ~3,533. The official rating is pending.
- Engine work complete. Only the required post-deadline public README and record checks remain.

## After the benchmark - 2026-12-17
- Renamed the project and UCI author to Astra 6.3 at the user's request. The engine reports Astra 6.3 chess 24hrs and ships as final/Astra63chess24hrs.exe. Commit a05c6fc preserves the original deadline executable and measurements.
- Rebuilt with the same weights and playing code. SHA-256 C3E249C06CB30FE81ED43C35F2CC7F4783D57FF028B7AF17D4C1571E6457F028. Defender reported no detection for the rebuilt executable.
- Passed 40 fastchess compliance checks, standalone UCI checks and 10 rule tests. Scores, nodes and principal variations matched king7 on all 12 depth-14 positions. Four sanity games against Stash 37 at 10+0.1 with 256 MB hash ended normally, two wins and two draws. These games are separate from the benchmark results.
