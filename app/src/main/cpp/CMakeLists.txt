cmake_minimum_required(VERSION 3.22.1)

project("specialneedsdictionary")

# ─── C++ standard ───────────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ─── Source files ────────────────────────────────────────────────────────────────
add_library(
    specialneedsdictionary
    SHARED

    # JNI bridge
    jni_bridge.cpp

    # Core dictionary engine
    dictionary/DictionaryEngine.cpp
    dictionary/WordEntry.cpp
    dictionary/SearchEngine.cpp

    # Braille translation
    braille/BrailleTranslator.cpp
    braille/BrailleGrade2.cpp

    # Motion capture processing
    motion/MotionProcessor.cpp
    motion/HandLandmarkAnalyzer.cpp
    motion/GestureClassifier.cpp

    # Audio processing helper
    audio/AudioProcessor.cpp
    audio/PhonemeEncoder.cpp

    # ASL data
    asl/ASLMapper.cpp
)

# ─── Include directories ────────────────────────────────────────────────────────
target_include_directories(specialneedsdictionary PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/dictionary
    ${CMAKE_CURRENT_SOURCE_DIR}/braille
    ${CMAKE_CURRENT_SOURCE_DIR}/motion
    ${CMAKE_CURRENT_SOURCE_DIR}/audio
    ${CMAKE_CURRENT_SOURCE_DIR}/asl
)

# ─── Android system libraries ───────────────────────────────────────────────────
find_library(log-lib    log)
find_library(android-lib android)

target_link_libraries(
    specialneedsdictionary
    ${log-lib}
    ${android-lib}
)

# ─── Compiler optimizations ─────────────────────────────────────────────────────
target_compile_options(specialneedsdictionary PRIVATE
    -O2
    -Wall
    -Wextra
    -ffast-math
)