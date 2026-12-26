cmake_minimum_required(VERSION 3.6)

set(APP_NAME GGNet)
project(${APP_NAME})

if(XCODE)
    if(NOT DEFINED CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET)
        SET (CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET 8.0)
    endif()
endif()

if(NOT DEFINED BUILD_ENGINE_DONE)
    set(COCOS2DX_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cocos2d)
    set(CMAKE_MODULE_PATH ${COCOS2DX_ROOT_PATH}/cmake/Modules/)

    include(CocosBuildSet)
    add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos ${ENGINE_BINARY_PATH}/cocos/core)
endif()

set(GAME_HEADER
    Classes/AppDelegate.h
    Classes/GGNetScene.h
)

set(GAME_SOURCE
    Classes/AppDelegate.cpp
    Classes/GGNetScene.cpp
)

if(ANDROID)
    list(APPEND GAME_SOURCE proj.android/app/jni/hellocpp/main.cpp)
elseif(WINDOWS)
    list(APPEND GAME_SOURCE proj.win32/main.cpp)
elseif(LINUX)
    list(APPEND GAME_SOURCE proj.linux/main.cpp)
endif()

add_executable(${APP_NAME} ${GAME_SOURCE} ${GAME_HEADER})
target_link_libraries(${APP_NAME} cocos2d)
target_include_directories(${APP_NAME} PRIVATE Classes)

cocos_build_setup(${APP_NAME})
