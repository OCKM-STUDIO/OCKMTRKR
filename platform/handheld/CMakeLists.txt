# Handheld front end: SDL2, 640x480, buttons only. For now one program, ockm-play,
# which plays a project; the editing UI follows (milestones 5 and 6).
find_package(SDL2 REQUIRED CONFIG)

add_executable(ockm-play player/main.cpp)
target_link_libraries(ockm-play PRIVATE ockm_core SDL2::SDL2)
target_compile_options(ockm-play PRIVATE -Wall -Wextra)

# Smoke test: render the shared fixture to a WAV without an audio device.
if(OCKM_CORE_TESTS)
  add_test(NAME handheld.play_render
           COMMAND ockm-play --budget rg40xxv --seconds 2 --wav ${CMAKE_CURRENT_BINARY_DIR}/fixture.wav tests/fixtures/demo-v12.trkr
           WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endif()

# The handheld app itself (OCKM TRKR on the RG40XXV).
add_executable(ockm-trkr app/main.cpp)
target_link_libraries(ockm-trkr PRIVATE ockm_core SDL2::SDL2)
target_compile_options(ockm-trkr PRIVATE -Wall -Wextra)
