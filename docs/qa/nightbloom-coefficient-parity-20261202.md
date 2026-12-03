# Night Bloom coefficient reuse — local A/B evidence, 2026-12-02

Base commit: `cc723850f6d253c4fb795540b982fbcdf84f3b55`. Baseline NightBloom.cpp Git blob: `276110b58a994d51907f2a71cd124478c617a2ab`. All four test-shim files were independently reconstructed and their Git blob hashes matched that commit. Candidate changes only coefficient calculation scheduling; the existing 8-sample countdown and 10 ms smoothing trajectory are retained. Update both channel coefficient banks when cutoff changes. No parameter ID, default, UI, state or plugin identity changes.

Local GCC 14, C++17, -O3 -DNDEBUG -Wall -Wextra -Werror, same input samples and parameter automation, block lengths 17/257/512, 2,000 blocks per configuration. The two versions each processed 6,285,000 channel samples across 4 rates and mono/stereo. Exact binary float equality was required, not approximate error. All eight passed. Repeated with -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer: all eight passed without reported sanitizer errors. Timing is unpaced source-level shim processing, single run, not DAW or real-time measurement.

| Hz | channels | baseline ms | candidate ms |
|---:|---:|---:|---:|
|44100|1|7.82853|6.1505|
|44100|2|13.6015|11.8123|
|48000|1|7.95804|6.26344|
|48000|2|13.8554|12.032|
|96000|1|7.73059|6.24194|
|96000|2|13.9387|12.1253|
|192000|1|7.60427|6.4059|
|192000|2|13.7269|11.9756|

## Reproduction

From repository root, use a full Git checkout containing the base commit. This does not need JUCE or network access.

```bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
git show cc723850f6d253c4fb795540b982fbcdf84f3b55:Plugins/NightBloom/NightBloom.cpp > "$tmp/base.cpp"
flags=(-std=c++17 -O3 -DNDEBUG -Wall -Wextra -Werror -ITests/shim)
g++ "${flags[@]}" -DcreatePluginFilter=baseFactory -c "$tmp/base.cpp" -o "$tmp/base.o"
g++ "${flags[@]}" -DcreatePluginFilter=optFactory -c Plugins/NightBloom/NightBloom.cpp -o "$tmp/opt.o"
g++ "${flags[@]}" Tests/nightbloom_ab.cpp "$tmp/base.o" "$tmp/opt.o" -o "$tmp/ab"
"$tmp/ab"
```

Replace optimization flags with the sanitizer flags above for the sanitized version. Exact-head native JUCE, Windows VST3 and physical FL Studio checks remain pending. No claim of improved harmonic quality or aliasing. Candidate staged separately so existing PR #16 Windows build can finish without cancellation.
