# Sourced by the app and test build scripts. DSP sources are pinned and vendored.
braids_flags=(-DTEST -Ivendor/braids -fwrapv -Wno-unused-local-typedef -Wno-unused-but-set-variable -Wno-unused-const-variable)
braids_sources=(vendor/braids/braids/{analog_oscillator,digital_oscillator,macro_oscillator,resources}.cc vendor/braids/stmlib/utils/random.cc)
# Plaits uses its own copy of the same stmlib revision. Compile it with -Ivendor/plaits only.
# Do not compile vendor/plaits/stmlib/utils/random.cc: it defines the same stmlib::Random state as the Braids file above.
plaits_flags=(-DTEST -Ivendor/plaits -fwrapv -Wno-unused-local-typedef -Wno-unused-but-set-variable -Wno-unused-const-variable)
plaits_sources=(vendor/plaits/plaits/**/*.cc vendor/plaits/stmlib/dsp/{atan,units}.cc src/PlaitsSynth.cpp)
