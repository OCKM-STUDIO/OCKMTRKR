# Platform-neutral core: engine, effects, sample editing and the Braids/Plaits adapters.
# No Cocoa, Foundation, SDL or ALSA headers may be used here.

set(VENDOR "${CMAKE_SOURCE_DIR}/vendor")

# Vendored DSP is pinned and kept close to upstream, so silence its harmless warnings.
set(OCKM_DSP_WARNINGS
    $<$<CXX_COMPILER_ID:AppleClang,Clang>:-Wno-unused-local-typedef>
    $<$<CXX_COMPILER_ID:GNU>:-Wno-unused-local-typedefs>
    -Wno-unused-but-set-variable
    $<$<CXX_COMPILER_ID:AppleClang,Clang>:-Wno-unused-const-variable>)

# The original fixed-point DSP intentionally wraps signed arithmetic and shifts
# negative values. Keep address and bounds checks; check UB in our own code.
set(OCKM_DSP_SANITIZE $<$<BOOL:${OCKM_SANITIZE}>:-fno-sanitize=shift,signed-integer-overflow>)

# Braids, with the stmlib copy that provides the single stmlib::Random state.
add_library(ockm_braids STATIC
    ${VENDOR}/braids/braids/analog_oscillator.cc
    ${VENDOR}/braids/braids/digital_oscillator.cc
    ${VENDOR}/braids/braids/macro_oscillator.cc
    ${VENDOR}/braids/braids/resources.cc
    ${VENDOR}/braids/stmlib/utils/random.cc)
target_include_directories(ockm_braids SYSTEM PUBLIC ${VENDOR}/braids)
target_compile_definitions(ockm_braids PUBLIC TEST)
target_compile_options(ockm_braids PUBLIC -fwrapv PRIVATE ${OCKM_DSP_WARNINGS} ${OCKM_DSP_SANITIZE})

# Plaits and its adapter. Compiled with the Plaits include path only, never the Braids one.
# vendor/plaits/stmlib/utils/random.cc is deliberately not compiled: it would define
# a second stmlib::Random state alongside the Braids copy.
file(GLOB_RECURSE OCKM_PLAITS_SOURCES CONFIGURE_DEPENDS ${VENDOR}/plaits/plaits/*.cc)
add_library(ockm_plaits STATIC
    ${OCKM_PLAITS_SOURCES}
    ${VENDOR}/plaits/stmlib/dsp/atan.cc
    ${VENDOR}/plaits/stmlib/dsp/units.cc
    synth/PlaitsSynth.cpp)
target_include_directories(ockm_plaits PRIVATE ${VENDOR}/plaits ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(ockm_plaits PRIVATE TEST)
target_compile_options(ockm_plaits PRIVATE -fwrapv ${OCKM_DSP_WARNINGS} ${OCKM_DSP_SANITIZE})

# Rings and its adapter. Rings' own DSP only; the shared stmlib (same eurorack revision) comes from
# the Plaits copy, and its compiled parts (units, random) from ockm_plaits and ockm_braids.
file(GLOB OCKM_RINGS_SOURCES CONFIGURE_DEPENDS ${VENDOR}/rings/rings/dsp/*.cc)
add_library(ockm_rings STATIC
    ${OCKM_RINGS_SOURCES}
    ${VENDOR}/rings/rings/resources.cc
    synth/RingsSynth.cpp
    engine/Reverb.cpp)
target_include_directories(ockm_rings PRIVATE ${VENDOR}/rings ${VENDOR}/plaits ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(ockm_rings PRIVATE TEST)
target_compile_options(ockm_rings PRIVATE -fwrapv ${OCKM_DSP_WARNINGS} ${OCKM_DSP_SANITIZE})
target_link_libraries(ockm_rings PRIVATE ockm_plaits $<LINK_ONLY:ockm_braids>)

# The BSS and 03 basses, FM Kit's drums and the keys: ockm-dsp's instruments (MIT, pinned in
# vendor/ockm-dsp) and the MPC Plugin SDK's dsp helpers they use (MIT, vendor/mpc-dsp), each
# behind an adapter.
add_library(ockm_instruments STATIC synth/BassSynth.cpp synth/HitSynth.cpp)
target_include_directories(ockm_instruments PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(ockm_instruments SYSTEM PRIVATE ${VENDOR}/ockm-dsp ${VENDOR}/mpc-dsp)
target_compile_features(ockm_instruments PRIVATE cxx_std_17)
target_compile_options(ockm_instruments PRIVATE ${OCKM_DSP_SANITIZE})

# Time-stretch and pitch-shift (Signalsmith Stretch and Linear, MIT, header-only), compiled once
# in engine/Stretch.cpp and always optimised: the library is up to 10x slower unoptimised.
add_library(ockm_stretch STATIC engine/Stretch.cpp)
target_include_directories(ockm_stretch PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
    ${VENDOR}/signalsmith-stretch/include ${VENDOR}/signalsmith-linear/include)
target_compile_features(ockm_stretch PRIVATE cxx_std_17)
target_compile_options(ockm_stretch PRIVATE -O2)

# Header-only core. Include as "engine/Engine.hpp", "synth/BraidsSynth.hpp" and so on.
add_library(ockm_core INTERFACE)
target_include_directories(ockm_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ockm_core INTERFACE ockm_braids ockm_plaits ockm_rings ockm_instruments ockm_stretch)
target_compile_features(ockm_core INTERFACE cxx_std_17)

# Voice benchmark: how many voices a machine can render in real time (see bench/voice_bench.cpp).
add_executable(voice_bench bench/voice_bench.cpp)
target_link_libraries(voice_bench PRIVATE ockm_core)
# The Shape demo: a small project and its audio (see bench/make_shape_demo.cpp).
add_executable(make_shape_demo bench/make_shape_demo.cpp)
target_link_libraries(make_shape_demo PRIVATE ockm_core)
# The user guide's demo project (see bench/make_guide_demo.cpp).
add_executable(make_guide_demo bench/make_guide_demo.cpp)
target_link_libraries(make_guide_demo PRIVATE ockm_core)

# Renders every built-in synth preset to WAV for listening (see bench/preset_render.cpp).
add_executable(preset_render bench/preset_render.cpp)
target_link_libraries(preset_render PRIVATE ockm_core)

if(OCKM_CORE_TESTS)
  add_test(NAME core.voice_bench_smoke COMMAND voice_bench --quick)
  foreach(test engine idle effects synth bass drums keys motion bounce shape midi mixer arrangement pattern_length sample_edit voice_budget project edit presets stretch pitch loudness)
    add_executable(core_${test}_test tests/${test}.cpp)
    target_link_libraries(core_${test}_test PRIVATE ockm_core)
    add_test(NAME core.${test} COMMAND core_${test}_test WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
    set_tests_properties(core.${test} PROPERTIES ENVIRONMENT "UBSAN_OPTIONS=halt_on_error=1")
  endforeach()
endif()
