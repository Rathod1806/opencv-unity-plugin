cmake_minimum_required(VERSION 3.20)
project(OpenCVUnityPlugin VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build with: -DANDROID_STL=none (libc++_static linked manually below)

# ---------------------------------------------------------------
# Platform detection
# ---------------------------------------------------------------
if(ANDROID)
    message(STATUS "Platform: Android (${ANDROID_ABI})")
    set(OpenCV_DIR "C:/CodeStuff/CPP/OpenCV/opencv4_android_build/install/sdk/native/jni")
    set(OUTPUT_DIR "${CMAKE_SOURCE_DIR}/../Build/Android/libs/${ANDROID_ABI}")
else()
    message(STATUS "Platform: Windows (Editor)")
    set(OpenCV_DIR "C:/CodeStuff/CPP/OpenCV/opencv4/install")
    set(OUTPUT_DIR "${CMAKE_SOURCE_DIR}/../Build/Windows")
endif()

# ---------------------------------------------------------------
# OpenCV
# On Android we skip highgui — it needs a display, doesn't exist on device
# ---------------------------------------------------------------
if(ANDROID)
    find_package(OpenCV REQUIRED COMPONENTS
        core imgproc videoio aruco objdetect)
else()
    find_package(OpenCV REQUIRED COMPONENTS
        core imgproc videoio highgui aruco objdetect)
endif()

# ---------------------------------------------------------------
# Sources
# ---------------------------------------------------------------
set(SOURCES
    src/core/Logger.cpp
    src/core/ResultStore.cpp
    src/core/CaptureManager.cpp
    src/core/TripleBuffer.cpp
    src/core/ProcessorThread.cpp
    src/processors/ProcessorRegistry.cpp
    src/processors/features/EdgeProcessor.cpp
    src/processors/features/GrayscaleProcessor.cpp
    src/processors/features/ArUcoProcessor.cpp
    src/processors/features/FaceDetectorProcessor.cpp
    src/bridge/PluginBridge.cpp
)

set(HEADERS
    src/core/Logger.h
    src/core/ResultStore.h
    src/core/CaptureManager.h
    src/core/TripleBuffer.h
    src/core/ProcessorThread.h
    src/processors/IProcessor.h
    src/processors/ProcessorRegistry.h
    src/processors/features/EdgeProcessor.h
    src/processors/features/GrayscaleProcessor.h
    src/processors/features/ArUcoProcessor.h
    src/processors/features/FaceDetectorProcessor.h
    src/bridge/PluginBridge.h
)

add_library(OpenCVUnityPlugin SHARED ${SOURCES} ${HEADERS})

target_include_directories(OpenCVUnityPlugin PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# ---------------------------------------------------------------
# Linking
# ---------------------------------------------------------------
if(ANDROID)
    # ANDROID_STL=none avoids the broken -static-libstdc++ from NDK r26+.
    # We restore the C++ headers and link libc++_static manually.
    #
    # The NDK stores libc++_static.a under sysroot/usr/lib/<triple>/
    # where <triple> is aarch64-linux-android (NOT aarch64-none-linux-android26).
    # ANDROID_LLVM_TRIPLE includes 'none' and the API level, so we build
    # the correct directory name by stripping those.

    set(NDK_LLVM_ROOT  "${ANDROID_NDK}/toolchains/llvm/prebuilt/windows-x86_64")
    set(NDK_LIBCXX_INC "${NDK_LLVM_ROOT}/sysroot/usr/include/c++/v1")

    # Derive the correct sysroot lib triple:
    # aarch64-none-linux-android26 -> aarch64-linux-android
    string(REPLACE "-none-" "-" NDK_ARCH_TRIPLE "${ANDROID_LLVM_TRIPLE}")
    string(REGEX REPLACE "[0-9]+$" "" NDK_ARCH_TRIPLE "${NDK_ARCH_TRIPLE}")

    set(NDK_LIBCXX_DIR "${NDK_LLVM_ROOT}/sysroot/usr/lib/${NDK_ARCH_TRIPLE}")

    message(STATUS "NDK arch triple : ${NDK_ARCH_TRIPLE}")
    message(STATUS "NDK libc++ dir  : ${NDK_LIBCXX_DIR}")

    # Verify the files exist and fail loudly if not
    if(NOT EXISTS "${NDK_LIBCXX_DIR}/libc++_static.a")
        message(FATAL_ERROR
            "libc++_static.a not found at: ${NDK_LIBCXX_DIR}/libc++_static.a\n"
            "Check your NDK path and ABI. ANDROID_LLVM_TRIPLE=${ANDROID_LLVM_TRIPLE}")
    endif()

    message(STATUS "libc++_static : ${NDK_LIBCXX_DIR}/libc++_static.a")
    message(STATUS "libc++abi     : ${NDK_LIBCXX_DIR}/libc++abi.a")

    # Restore C++ headers stripped by -nostdinc++
    target_include_directories(OpenCVUnityPlugin PRIVATE "${NDK_LIBCXX_INC}")

    target_link_libraries(OpenCVUnityPlugin PRIVATE
        ${OpenCV_LIBS}
        android
        log
        camera2ndk
        mediandk
        "${NDK_LIBCXX_DIR}/libc++_static.a"
        "${NDK_LIBCXX_DIR}/libc++abi.a"
    )

    # Android 15+ requires 16KB page alignment on ARM64.
    target_link_options(OpenCVUnityPlugin PRIVATE
        -Wl,-z,max-page-size=16384
    )
else()
    target_link_libraries(OpenCVUnityPlugin PRIVATE
        ${OpenCV_LIBS}
    )
    target_compile_definitions(OpenCVUnityPlugin PRIVATE
        OPENCV_UNITY_EXPORTS
        _CRT_SECURE_NO_WARNINGS
    )
endif()

# ---------------------------------------------------------------
# Output
# ---------------------------------------------------------------
set_target_properties(OpenCVUnityPlugin PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${OUTPUT_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${OUTPUT_DIR}"
)

# ---------------------------------------------------------------
# Windows post-build: copy OpenCV DLLs and Haar cascade
# ---------------------------------------------------------------
if(WIN32)
    add_custom_command(TARGET OpenCVUnityPlugin POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:OpenCVUnityPlugin>
            $<TARGET_FILE_DIR:OpenCVUnityPlugin>
        COMMAND_EXPAND_LISTS
    )
    add_custom_command(TARGET OpenCVUnityPlugin POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${OpenCV_DIR}/etc/haarcascades/haarcascade_frontalface_default.xml"
            "$<TARGET_FILE_DIR:OpenCVUnityPlugin>/haarcascade_frontalface_default.xml"
    )
endif()

# ---------------------------------------------------------------
# Summary
# ---------------------------------------------------------------
message(STATUS "OpenCV version   : ${OpenCV_VERSION}")
message(STATUS "OpenCV includes  : ${OpenCV_INCLUDE_DIRS}")
message(STATUS "OpenCV libs      : ${OpenCV_LIBS}")
message(STATUS "Output directory : ${OUTPUT_DIR}")