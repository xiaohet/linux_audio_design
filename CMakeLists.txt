cmake_minimum_required(VERSION 3.10)

project(AudioProject)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)
if(BUILD_TESTING)
    find_package(Threads REQUIRED)
    add_executable(audio_transport_test src/audio_transport.cpp tests/audio_transport_test.cpp)
    target_include_directories(audio_transport_test PRIVATE include)
    target_link_libraries(audio_transport_test PRIVATE Threads::Threads)
    add_test(NAME audio_transport COMMAND audio_transport_test)
    add_executable(sound_preset_test src/sound_preset.cpp tests/sound_preset_test.cpp)
    target_include_directories(sound_preset_test PRIVATE include)
    add_test(NAME sound_preset COMMAND sound_preset_test)
endif()

include_directories(
    include
)


add_executable(
    audio_project

    src/audio_gain.cpp
    src/audio_filter.cpp
    src/read_wav_file.cpp
    src/write_wav_file.cpp
)

target_compile_definitions(audio_project PRIVATE
    DEFAULT_PROJECT_DIR="${CMAKE_SOURCE_DIR}"
    DEFAULT_DATA_DIR="${CMAKE_SOURCE_DIR}/data"
)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(PkgConfig REQUIRED)
    find_package(Threads REQUIRED)
    pkg_check_modules(ALSA REQUIRED IMPORTED_TARGET alsa)

    add_executable(realtime_audio
        src/realtime_audio.cpp
        src/audio_config.cpp
        src/audio_transport.cpp
        src/command_interface.cpp
        src/deepfilter_processor.cpp
        src/mcp3008.cpp
        src/pcm_device.cpp
        src/realtime_processor.cpp
        src/sound_preset.cpp
        src/web_control_server.cpp
    )
    target_link_libraries(realtime_audio PRIVATE PkgConfig::ALSA Threads::Threads ${CMAKE_DL_LIBS})
    target_compile_definitions(realtime_audio PRIVATE DEFAULT_DATA_DIR="${CMAKE_SOURCE_DIR}/data")
    target_compile_options(realtime_audio PRIVATE -Wall -Wextra -Wpedantic)

    if(BUILD_TESTING)
        add_executable(audio_pipeline_test
            tests/audio_pipeline_test.cpp
            src/audio_transport.cpp
            src/audio_config.cpp
            src/realtime_processor.cpp
            src/sound_preset.cpp
            src/deepfilter_processor.cpp
        )
        target_link_libraries(audio_pipeline_test PRIVATE PkgConfig::ALSA Threads::Threads ${CMAKE_DL_LIBS})
        target_compile_options(audio_pipeline_test PRIVATE -Wall -Wextra -Wpedantic)
        add_test(NAME audio_pipeline COMMAND audio_pipeline_test)
    endif()

    add_executable(mcp3008_test
        src/mcp3008.cpp
        src/mcp3008_test.cpp
    )
    target_compile_options(mcp3008_test PRIVATE -Wall -Wextra -Wpedantic)

    add_executable(deepfilter_benchmark
        src/deepfilter_benchmark.cpp
        src/read_wav_file.cpp
        src/write_wav_file.cpp
    )
    target_link_libraries(deepfilter_benchmark PRIVATE ${CMAKE_DL_LIBS})
    target_compile_options(deepfilter_benchmark PRIVATE -Wall -Wextra -Wpedantic)
else()
    message(STATUS "realtime_audio is only built on Linux (ALSA required)")
endif()

