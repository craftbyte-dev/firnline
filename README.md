# firnline

firnline reads snow pit observations and says what they mean for avalanche stability. It reads
the layers, temperatures and stability tests an observer writes down, and the records of an
automatic weather station and the long profile of an avalanche path, and works out:

- the load each layer carries and the shear stress on it, on any slope;
- the rating of each compression, extended column, rutschblock and propagation saw test;
- the structural lemons at every interface (the threshold sum approach);
- skier stability indices from shear frame tests with the Föhn skier load;
- temperature gradients, and heat conduction through the pack under a cold or swinging surface;
- settlement of the layers under their own weight;
- ram penetrometer resistance set against hand hardness;
- liquid water, the wetting front, capillary barriers and cold content in a wet pack;
- one stability rating that weighs all of the above;
- persistent weak layers followed through a series of pits;
- new snow, its density and the snow the wind could carry, day by day from a station;
- runout by the alpha-beta model, and speed and impact pressure down a path by the PCM model;
- the size of the avalanche a weak layer would release.

It draws a pit as an SVG snow profile and writes it as CAAML 6, JSON or CSV.

## Building

firnline is C++20 with no dependencies outside the standard library. The tests use Catch2 3.8,
which CMake fetches.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

It builds with GCC 14, Clang 18, Apple Clang and MSVC 2022. `-DFIRNLINE_WARNINGS_AS_ERRORS=ON`
turns warnings into errors, `-DFIRNLINE_ENABLE_COVERAGE=ON` builds for gcovr and
`-DFIRNLINE_SANITIZE=ON` builds with the address and undefined behaviour sanitizers.
`cmake --install build` installs the program, the `firnline_core` library and its headers.

## Commands

Every command takes `--help`. A file argument of `-` reads standard input.

| command | what it does |
| --- | --- |
| `profile` | print the layers of a pit |
| `load` | weigh each layer and the stress it puts on the snow below |
| `temperature` | print snow temperatures and the gradients between them |
| `thermal` | run heat through the pit under a cold or swinging surface |
| `settle` | settle the layers under their own weight |
| `tests` | rate the stability tests of a pit |
| `lemons` | count the structural lemons at every interface |
| `skier` | work out skier stability indices at shear frame tests |
| `stability` | weigh all the evidence of a pit into one rating, or sum up several pits |
| `wet` | find the liquid water in a pit and where it could stop |
| `ram` | turn a ram penetrometer profile into resistance and hardness |
| `size` | weigh the slab a weak layer would release and give its size |
| `track` | follow persistent weak layers through a series of pits |
| `check` | look over pits for readings that contradict each other |
| `chart` | draw a pit as an SVG snow profile |
| `caaml` | write a pit as a CAAML 6 snow profile |
| `station` | sum weather station records day by day |
| `runout` | estimate how far an avalanche path runs with the alpha-beta model |
| `pcm` | run an avalanche down a path with the PCM speed model |

For example:

```sh
firnline stability examples/combe-noire.pit
firnline stability examples/combe-noire.pit examples/lynx-ridge.pit examples/powder-basin-imperial.pit
firnline lemons --csv examples/combe-noire.pit
firnline thermal --surface -15 --swing 6 --hours 48 examples/lynx-ridge.pit
firnline track examples/season/2025-02-03.pit examples/season/2025-02-12.pit examples/season/2025-02-26.pit
firnline size --depth 43 --width 80 --length 120 examples/combe-noire.pit
firnline chart --out combe-noire.svg examples/combe-noire.pit
firnline station examples/combe-noire-station.csv
firnline runout examples/grand-couloir-path.csv
firnline pcm --mu 0.22 --md 1500 examples/grand-couloir-path.csv
```

`check` exits with 3 when it finds something to look at. Every command exits with 1 when its
input cannot be read and with 2 for a command line it cannot run.

## Pit files

A pit file is plain text in sections. Heights are in centimetres above the ground, `-` marks a
value that was not recorded and `#` starts a comment.

```ini
[site]
name = Combe Noire study slope
date = 2025-02-11 10:40
observer = MR
elevation = 2380
aspect = NE
slope = 36
air = -6.5
hs = 165

[layers]
# top bottom grain size hardness density wetness comment
165 158 PP   1     F   65  D
122 119 SHsu 4-6   F-  -   D  buried 30 Jan

[temperatures]
165 -9.0
100 -3.8

[tests]
ECTP12 down 43
CT14 SP down 43
PST 32/100 End down 43
SF 0.62 down 43

[ram]
hammer = 1
tube = 1
0 0 8
3 20 30
```

- Grains are the classes and subclasses of the International Classification for Seasonal Snow
  on the Ground, such as `FC`, `FCxr` or `DHcp`, with an optional secondary form after a slash.
- Hand hardness runs `F`, `4F`, `1F`, `P`, `K`, `I` with `+` and `-` and ranges such as `4F-1F`.
- Wetness is `D`, `M`, `W`, `V` or `S`, or a range of two neighbours such as `M-W`.
- Tests are written as field books write them and located by depth (`down 43`) or height
  (`at 122`).
- `measured = from surface` reads layers and temperatures as depths from the surface.
- `units = imperial` reads inches, feet and Fahrenheit.

## Station and path files

Station records are CSV with a header naming `time`, `hs`, `ta`, `vw`, `vwg`, `dw` and `rh` in
any order. Path profiles are CSV rows of `distance,elevation` in metres from the top of the
starting zone down. See `examples/` for both.

## Methods

- Density from hand hardness and grain class follows the shape of Geldsetzer and Jamieson (2000).
- Ram resistance bands and grain classes are those of Fierz and others (2009).
- Test ratings use the thresholds of Simenhois and Birkeland (2009), Schweizer and Jamieson (2010)
  and Gauthier and Jamieson (2008).
- Lemons follow Schweizer and Jamieson (2007); skier stress Föhn (1987); the size correction of
  shear frames Sommerfeld (1980).
- Snow conductivity is Sturm and others (1997); settlement Anderson (1976).
- New snow density is Hedstrom and Pomeroy (1998); drift transport Tabler (1991).
- Runout is Lied and Bakkehøi (1980); avalanche speed Perla, Cheng and McClung (1980).
- Avalanche sizes are the Canadian scale of McClung and Schaerer (2006).

These are field tools. They summarise what the observations show and do not replace the judgement
of a trained observer on the slope.
