# Investigating the first-turn battle freeze

Start with a normal in-game save and the **unmodified** [web patcher](https://oliverdesa.github.io/Sacred-Gold-Reforged/) output for
`alpha6-hardware-prestatus` (commit `803dc7f`). These are the project's battle
integration routines and a local builder for replacing individual routines.
The original game, imported engine internals, animation assets and other
parts of the release stay in your local ROM. See [third-party notices](../../THIRD_PARTY_NOTICES.md).

## Reproduce first

The report describes a visual freeze with continuing music when confirming the
first move. PokéDaisy with melonDS or BananaDS and Fulldex were affected.
Standalone melonDS and PokéDaisy with DSperate completed the battle in the
reporter's tests. Creating a state during the transition **without loading it**
reportedly prevented the freeze for that battle. The cause is open.

1. Back up your save. Start from a cold boot with automatic state loading off.
   Record device, OS, frontend and core versions, JIT/interpreter, renderer,
   speed, battle type, combatants, move and whether animations are enabled.
2. Confirm a move without creating a state. Repeat from the same in-game save,
   creating a state during the intro on the second run. Compare with standalone
   melonDS on the same ROM. Keep test saves separate and avoid loading states
   across builds. Record successes out of attempts for each case.
3. If possible, compare battle animations on/off and a pause/resume without
   serialization as separate controls. Capture the frozen PCs before saving
   a state or changing speed. Continuing music alone cannot locate the stall.

## Build from this directory

Use Python 3.11+, Clang with ARM support and LLVM's llvm-readobj. No SDK,
Python packages or historical builds required. On Linux install clang and llvm
and select the versioned binaries if necessary. On macOS install Xcode command
line tools and Homebrew LLVM, then set
`export LLVM_READOBJ="$(brew --prefix llvm)/bin/llvm-readobj"`.
The optional `CLANG` and `LLVM_READOBJ` variables each take one executable path.
The full match was tested with Apple Clang 15.0.0 (clang-1500.3.9.4) and
llvm-readobj 23.1.3. Other compilers can change C code size or entry offsets.
Use the assembly-only check below first.

Expected input is 268435456 bytes, SHA-1 `bd99f3743fba4eb88be70bccdd837df7e1387d87`.
The builder checks SHA-256 before compiling. It refuses other releases and
existing output files. Commands below assume a POSIX shell.

```sh
cd source/battle
ROM="$HOME/Downloads/SacredGoldReforged.nds"
mkdir -p ../../output
python3 build.py "$ROM" --only main
python3 build.py "$ROM" --only main --trace-return --out ../../output/trace.nds
```

The first command should print `identical`. The second makes a diagnostic ROM
with one extra phase marker. It needs a debugger or memory viewer to observe.
It does not fix the freeze. Reproduce on the release first, as instrumentation
can change timing.

## Edit, rebuild and test on your device

Use the web patcher once. Keep its output unchanged as `$ROM` for every
experiment. Continue in the same terminal from the steps above.

For a source experiment, run the baseline check on the same modules before
editing. Omit all --only flags for a full check of the twelve included modules.

```sh
python3 build.py "$ROM" --only particle_read --only particle_allocate
# Edit heartgold_particle_read.c or heartgold_particle_allocate.c, then build.
python3 build.py "$ROM" --only particle_read --only particle_allocate --out ../../output/particles.nds
```

Without --out any difference fails the check. If the baseline differs,
match the compiler or restrict the build to matching modules. Each build
starts from the release. Repeat --only for every change you want together.
The builder checks fixed export positions, size and unresolved text relocations.
Preserve the calling convention and slot limits in [build.py](build.py).
Never expand a slot into adjacent code or state.

1. Check that the intended module prints `changed`. Record the output SHA-256.
2. Copy `output/particles.nds` from the repository to your device under a
   separate filename. Use a copy of your backed-up in-game save in the
   emulator's save folder or import it through the frontend.
3. Cold boot the experimental ROM with automatic state loading disabled.
   Repeat the same battle and move on the same core. Compare with the
   unmodified release before trying the save-state workaround.
4. Edit again and rerun the build command with a fresh output name such as
   `../../output/particles-02.nds`. Always use the original `$ROM` as input.
5. [Submit your source changes and test results](#send-a-pull-request).

## Run the particle tests

Run the host particle regression without a ROM from this directory. It checks
normal reads, heap fallback and failure of both allocations using mocks.

```sh
mkdir -p ../../output
clang -std=c11 -Wall -Wextra -Werror -DHEARTGOLD_PARTICLE_READ_TEST \
  test_particles.c heartgold_particle_allocate.c heartgold_particle_read.c \
  -o ../../output/test_particles
../../output/test_particles
```

## ARM9 debugging map

Read little-endian words while overlay 129 is loaded. Addresses below are
hexadecimal. Breakpoints use even addresses for Thumb code.

| Address | What to inspect |
| --- | --- |
| 021E59C0 | [Frame callback](heartgold_main.S). Compare the counter across several samples. |
| 021E6104 | Phase 2 before dispatch, 5 on return in the trace build only, 3 on completion, FF on adapter trap. |
| 021E6108 | Entry count. A rising count means the callback keeps running. |
| 021E6114 | Route 1 calls the imported engine at 0222EA90, route 2 calls native code at 0203E3AC. |
| 021E611C / 021E6120 | Trap argument and link register if phase is FF. |
| 021E5974 | [Lower-screen setup](heartgold_touch_display.S) after the graphics enable call at 0228DD24. |
| 02217B0C | Particle hook to [reader](heartgold_particle_read.c) at 021E6790. Check whether the failing move reaches it. |
| 021E5CBC | [Allocator](heartgold_particle_allocate.c). Tail heap 8013 retries on 8012 after failure. Check return r0. |

If the counter stops in phase 2, sample the ARM9 PC and LR repeatedly and
check whether the dispatch call returns. A flat counter after phase 5 suggests
looking at the caller and scheduling between callbacks. Compare the same
points in a working run. A single sample cannot establish a deadlock.
The previous [Mira and Tri Attack issues](../../patcher/KNOWN_ISSUES.md)
involved allocation failures. There is no confirmed link to this report.

[Battle setup](heartgold_battle_adapter.c) selects eligible fights.
[AI](heartgold_ai_heap.S) and [network](heartgold_partner_net_heap.S)
heap overrides target special multi-trainer formats. Also inspect
[sound](heartgold_sound.c), [capacity checks](heartgold_sound_capacity_guard.S)
and [archive services](heartgold_services.c) if traces lead there.

## Send a pull request

Fork the repository, branch from main and open a PR back to main. Include the
smallest source change, build command, compiler version, output hash, before
and after counts, and any relevant PC, LR and phase samples. Include a regression
test if possible. Keep ROMs, patches, saves, states, raw memory dumps and
extracted game files out of commits and attachments. A source PR does not
automatically publish a new patcher release.
