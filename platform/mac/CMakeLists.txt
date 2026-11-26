# macOS front end: Cocoa UI, Core Audio output and Core MIDI input on the shared core.

add_library(ockm_mac_frameworks INTERFACE)
target_link_libraries(ockm_mac_frameworks INTERFACE
    "-framework AVFoundation" "-framework Cocoa" "-framework AudioToolbox"
    "-framework CoreMIDI" "-framework UniformTypeIdentifiers")

add_executable(TrackerMac src/main.mm)
target_compile_options(TrackerMac PRIVATE -fobjc-arc -Wall -Wextra -Wno-unused-parameter)
target_link_libraries(TrackerMac PRIVATE ockm_core ockm_mac_frameworks)

# Assemble "OCKM TRKR.app" with the executable name, bundle id and resources the
# app has always used, so saved sessions, favourites and MIDI preferences still open.
if(OCKM_APP_DIR)
  set(contents "${OCKM_APP_DIR}/Contents")
  add_custom_command(TARGET TrackerMac POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E make_directory "${contents}/MacOS" "${contents}/Resources"
      # Copy then rename, so a running copy of the app is never overwritten in place.
      COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:TrackerMac> "${contents}/MacOS/TrackerMac.new"
      COMMAND ${CMAKE_COMMAND} -E rename "${contents}/MacOS/TrackerMac.new" "${contents}/MacOS/TrackerMac"
      COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist "${contents}/Info.plist"
      COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/assets/TrackerMac.icns "${contents}/Resources/TrackerMac.icns"
      COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_SOURCE_DIR}/LICENSE ${CMAKE_SOURCE_DIR}/THIRD_PARTY_NOTICES.md "${contents}/Resources/"
      COMMENT "Assembling ${OCKM_APP_DIR}"
      VERBATIM)
endif()

# Front-end tests. Most include src/main.mm directly, so they stay Mac-only.
foreach(test persistence editor workflow sample_editor synth_browser synth_presets pattern_length)
  add_executable(mac_${test}_test tests/${test}.mm)
  target_compile_options(mac_${test}_test PRIVATE -fobjc-arc)
  target_link_libraries(mac_${test}_test PRIVATE ockm_core ockm_mac_frameworks)
  add_test(NAME mac.${test} COMMAND mac_${test}_test WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(mac.${test} PROPERTIES ENVIRONMENT "UBSAN_OPTIONS=halt_on_error=1")
endforeach()

add_executable(mac_library_test tests/library.mm)
target_compile_options(mac_library_test PRIVATE -fobjc-arc)
target_link_libraries(mac_library_test PRIVATE "-framework Foundation")
add_test(NAME mac.library COMMAND mac_library_test WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
set_tests_properties(mac.library PROPERTIES ENVIRONMENT "UBSAN_OPTIONS=halt_on_error=1")
