# Stone Phaser as a WCLAP, mono or stereo: CIRCUIT_FORGE_BUNDLE says which, stone-phaser or stone-phaser-stereo, the folders in
# plugins/. See docs/dpf.md in circuit-forge.
cmake_minimum_required(VERSION 3.25)
project(stone-phaser VERSION 0.1.2 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")
set(CIRCUIT_FORGE_BUNDLE "stone-phaser" CACHE STRING "Which phaser")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(PLUGIN "${ROOT}/plugins/${CIRCUIT_FORGE_BUNDLE}")
set(CIRCUIT_FORGE_DPF "${ROOT}/dpf")
include("${CIRCUIT_FORGE}/cmake/circuit-forge-dpf.cmake")

set(BUNDLE "${CMAKE_BINARY_DIR}/${CIRCUIT_FORGE_BUNDLE}.wclap")
if(EMSCRIPTEN)
    # The stereo plugin has the same editor, with one more knob
    set(UI "${ROOT}/plugins/stone-phaser/ui")
    add_executable(stone-phaser
        "${PLUGIN}/PhaserUI.cpp"
        "${PLUGIN}/Artwork.cpp"
        "${UI}/components/KnobSkin.cpp"
        "${UI}/components/SkinIndicator.cpp"
        "${UI}/components/SkinSlider.cpp"
        "${UI}/components/SkinToggleButton.cpp"
        "${UI}/FontEngine.cpp"
        "${UI}/Cairo++.cpp"
        cairo/cairo.cpp)
    target_include_directories(stone-phaser PRIVATE cairo)
    circuit_forge_dpf_editor(stone-phaser BUNDLE "${BUNDLE}" INFO "${PLUGIN}/meta")
else()
    # Without -ffast-math, which the original's own build has: the guards against infinity and not-a-number need it off
    add_executable(stone-phaser "${PLUGIN}/PhaserPlugin.cpp")
    target_compile_definitions(stone-phaser PRIVATE WCLAP_DPF_VERSION="${PROJECT_VERSION}"
        WCLAP_DPF_DESCRIPTION="A classic analog phaser effect")
    circuit_forge_dpf_module(stone-phaser BUNDLE "${BUNDLE}" INFO "${PLUGIN}/meta")
endif()
target_sources(stone-phaser PRIVATE "${PLUGIN}/PhaserShared.cpp" "${PLUGIN}/gen/StonePhaserDsp.cpp")
target_include_directories(stone-phaser PRIVATE "${PLUGIN}/gen" "${ROOT}/plugins/stone-phaser" "${ROOT}/thirdparty/blink")
