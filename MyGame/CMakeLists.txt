#/****************************************************************************
# Copyright (c) 2013-2014 cocos2d-x.org
# Copyright (c) 2015-2017 Chukong Technologies Inc.
#
# http://www.cocos2d-x.org
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:

# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.

# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
# ****************************************************************************/

cmake_minimum_required(VERSION 3.15)

set(APP_NAME MyGame)

project(${APP_NAME})

# ????????? UTF-8 ????????????????????? Windows ??? MSVC ???????????? GBK ????????????
# UTF-8 ???????????????????????????????????????????????????????????????????????????
# ??????????????????????????????????????????????????????/?????????????????????????????????????????????
if(MSVC)
    add_compile_options(/utf-8)
endif()

set(COCOS2DX_ROOT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cocos2d" CACHE PATH "Cocos2d-x 3.17.2 directory")

option(D_TESTS_ONLY "Build the console tests without compiling the Cocos engine" OFF)
set(RAPIDJSON_DIR "${COCOS2DX_ROOT_PATH}/external/json" CACHE PATH "RapidJSON 1.1.0 headers")
if(NOT EXISTS "${RAPIDJSON_DIR}/document.h")
    message(FATAL_ERROR "Need RapidJSON headers. See scripts/setup-engine.ps1 or specify RAPIDJSON_DIR.")
endif()

set(LAN_SOURCES
    Classes/network/NetworkTransport.cpp
    Classes/network/CommandCodec.cpp
    Classes/network/CoopBattle.cpp
    Classes/network/BattleSync.cpp)
set(LAN_HEADERS
    Classes/network/NetworkTransport.h
    Classes/network/CommandCodec.h
    Classes/network/CoopBattle.h
    Classes/network/BattleSync.h
    Classes/network/RoomState.h)

# ??????????????????????????????????????????????????? OpenGL???
include(CTest)
if(BUILD_TESTING)
    add_library(TestCore STATIC
        Classes/battle/Battle.cpp Classes/battle/CardPile.cpp
        Classes/battle/CardEffect.cpp Classes/content/CardDatabase.cpp
        ${LAN_SOURCES} ${LAN_HEADERS})
    target_compile_features(TestCore PUBLIC cxx_std_14)
    target_include_directories(TestCore PUBLIC Classes PRIVATE "${RAPIDJSON_DIR}")
    if(WIN32)
        target_link_libraries(TestCore PUBLIC ws2_32)
    endif()
    foreach(suite IN ITEMS CardEffect Battle Transport CoopBattle Network)
        add_executable(${suite}Tests tests/${suite}Test.cpp)
        target_link_libraries(${suite}Tests PRIVATE TestCore)
        add_test(NAME ${suite}Tests COMMAND ${suite}Tests)
        set_tests_properties(${suite}Tests PROPERTIES TIMEOUT 45)
    endforeach()
endif()
if(D_TESTS_ONLY)
    return()
endif()
# Select the runnable game when this CMake solution opens in Visual Studio.
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${APP_NAME})
if(NOT EXISTS "${COCOS2DX_ROOT_PATH}/cocos/CMakeLists.txt")
    message(FATAL_ERROR "Cocos2d-x 3.17.2 not found. See scripts/setup-engine.ps1.")
endif()

set(CMAKE_MODULE_PATH ${COCOS2DX_ROOT_PATH}/cmake/Modules/)

include(CocosBuildSet)
add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos ${ENGINE_BINARY_PATH}/cocos/core)

# record sources, headers, resources...
set(GAME_SOURCE)
set(GAME_HEADER)

set(GAME_RES_FOLDER
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources"
    )
if(APPLE OR WINDOWS)
    cocos_mark_multi_resources(common_res_files RES_TO "Resources" FOLDERS ${GAME_RES_FOLDER})
endif()

# add cross-platforms source files and header files
list(APPEND GAME_SOURCE
     Classes/AppDelegate.cpp
     Classes/HelloWorldScene.cpp

     # ---- ??????????????? ----
     Classes/battle/Battle.cpp
     Classes/battle/CardEffect.cpp
     Classes/battle/CardPile.cpp

     # ---- ???????????? ----
     Classes/content/CardDatabase.cpp
     Classes/content/EntityDatabase.cpp
     )
list(APPEND GAME_HEADER
     Classes/AppDelegate.h
     Classes/HelloWorldScene.h

     # ---- ??????????????? ----
     Classes/battle/Battle.h
     Classes/battle/BattleObserver.h
     Classes/battle/BattleRules.h
     Classes/battle/Card.h
     Classes/battle/CardEffect.h
     Classes/battle/CardPile.h
     Classes/battle/EntityDefinition.h
     Classes/battle/RunState.h
     Classes/battle/TurnState.h

     # ---- ???????????? ----
     Classes/content/CardDatabase.h
     Classes/content/CharacterDefinition.h
     Classes/content/EntityDatabase.h
     Classes/content/RelicDefinition.h
     Classes/content/RunRules.h
     )


# ---- C: UI and scenes (append only) ----
list(APPEND GAME_SOURCE
     Classes/ui/Theme.cpp
     Classes/ui/Art.cpp
     Classes/ui/UiButton.cpp
     Classes/ui/Toast.cpp
     Classes/ui/CardText.cpp
     Classes/ui/CardView.cpp
     Classes/ui/EntityView.cpp
     Classes/ui/BattleHud.cpp
     Classes/ui/BattleLogView.cpp
     Classes/ui/BattleFx.cpp
     Classes/scene/BaseScene.cpp
     Classes/scene/SceneRouter.cpp
     Classes/scene/MapViewData.cpp
     Classes/scene/MapNodeView.cpp
     Classes/scene/MainMenuScene.cpp
     Classes/scene/MapScene.cpp
     Classes/scene/CharacterSelectScene.cpp
     Classes/scene/BattleScene.cpp
     Classes/scene/RestScene.cpp
     Classes/scene/TreasureScene.cpp
     Classes/scene/DeckScene.cpp
     )
list(APPEND GAME_HEADER
     Classes/ui/Theme.h
     Classes/ui/Art.h
     Classes/ui/UiButton.h
     Classes/ui/Toast.h
     Classes/ui/CardText.h
     Classes/ui/CardView.h
     Classes/ui/EntityView.h
     Classes/ui/BattleHud.h
     Classes/ui/BattleLogView.h
     Classes/ui/BattleFx.h
     Classes/scene/BaseScene.h
     Classes/scene/SceneRouter.h
     Classes/scene/MapViewData.h
     Classes/scene/MapNodeView.h
     Classes/scene/MainMenuScene.h
     Classes/scene/MapScene.h
     Classes/scene/CharacterSelectScene.h
     Classes/scene/BattleScene.h
     Classes/scene/RestScene.h
     Classes/scene/TreasureScene.h
     Classes/scene/DeckScene.h
     Classes/scene/RunProgress.h
     )
# ---- D: ?????????????????????????????? ----
list(APPEND GAME_SOURCE ${LAN_SOURCES} Classes/scene/RoomScene.cpp Classes/app/SettingsLayer.cpp)
list(APPEND GAME_HEADER ${LAN_HEADERS} Classes/scene/RoomScene.h Classes/app/SettingsLayer.h)

if(ANDROID)
    # change APP_NAME to the share library name for Android, it's value depend on AndroidManifest.xml
    set(APP_NAME MyGame)
    list(APPEND GAME_SOURCE
         proj.android/app/jni/hellocpp/main.cpp
         )
elseif(LINUX)
    list(APPEND GAME_SOURCE
         proj.linux/main.cpp
         )
elseif(WINDOWS)
    list(APPEND GAME_HEADER
         proj.win32/main.h
         proj.win32/resource.h
         )
    list(APPEND GAME_SOURCE
         proj.win32/main.cpp
         proj.win32/game.rc
         ${common_res_files}
         )
elseif(APPLE)
    if(IOS)
        list(APPEND GAME_HEADER
             proj.ios_mac/ios/AppController.h
             proj.ios_mac/ios/RootViewController.h
             )
        set(APP_UI_RES
            proj.ios_mac/ios/LaunchScreen.storyboard
            proj.ios_mac/ios/LaunchScreenBackground.png
            proj.ios_mac/ios/Images.xcassets
            )
        list(APPEND GAME_SOURCE
             proj.ios_mac/ios/main.m
             proj.ios_mac/ios/AppController.mm
             proj.ios_mac/ios/RootViewController.mm
             proj.ios_mac/ios/Prefix.pch
             ${APP_UI_RES}
             )
    elseif(MACOSX)
        set(APP_UI_RES
            proj.ios_mac/mac/Icon.icns
            proj.ios_mac/mac/Info.plist
            )
        list(APPEND GAME_SOURCE
             proj.ios_mac/mac/main.cpp
             proj.ios_mac/mac/Prefix.pch
             ${APP_UI_RES}
             )
    endif()
    list(APPEND GAME_SOURCE ${common_res_files})
endif()

# mark app complie info and libs info
set(all_code_files
    ${GAME_HEADER}
    ${GAME_SOURCE}
    )
if(NOT ANDROID)
    add_executable(${APP_NAME} ${all_code_files})
else()
    add_library(${APP_NAME} SHARED ${all_code_files})
    add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos/platform/android ${ENGINE_BINARY_PATH}/cocos/platform)
    target_link_libraries(${APP_NAME} -Wl,--whole-archive cpp_android_spec -Wl,--no-whole-archive)
endif()

target_link_libraries(${APP_NAME} cocos2d)
target_compile_features(${APP_NAME} PRIVATE cxx_std_14)

if(WIN32)
    target_link_libraries(${APP_NAME} ws2_32)
endif()
target_include_directories(${APP_NAME} PRIVATE "${RAPIDJSON_DIR}")

target_include_directories(${APP_NAME}
        PRIVATE Classes
        PRIVATE ${COCOS2DX_ROOT_PATH}/cocos/audio/include/
)

# mark app resources
setup_cocos_app_config(${APP_NAME})
if(APPLE)
    set_target_properties(${APP_NAME} PROPERTIES RESOURCE "${APP_UI_RES}")
    if(MACOSX)
        set_target_properties(${APP_NAME} PROPERTIES
                              MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/mac/Info.plist"
                              )
    elseif(IOS)
        cocos_pak_xcode(${APP_NAME} INFO_PLIST "iOSBundleInfo.plist.in")
        set_xcode_property(${APP_NAME} ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon")
        set_xcode_property(${APP_NAME} DEVELOPMENT_TEAM "")
        set_xcode_property(${APP_NAME} CODE_SIGN_IDENTITY "iPhone Developer")
    endif()
elseif(WINDOWS)
    cocos_copy_target_dll(${APP_NAME})
    # Cocos 3.17.2 ??? OpenAL / Vorbis ?????? VC++ 2012 x86 ????????????
    # ??????????????? SDK ????????? exe ?????????????????????????????????
    set(COCOS_AUDIO_CRT "${COCOS2DX_ROOT_PATH}/tools/cocos2d-console/plugins/plugin_jscompile/bin/msvcr110.dll")
    if(EXISTS "${COCOS_AUDIO_CRT}" AND CMAKE_SIZEOF_VOID_P EQUAL 4)
        add_custom_command(TARGET ${APP_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${COCOS_AUDIO_CRT}"
                    "$<TARGET_FILE_DIR:${APP_NAME}>/msvcr110.dll" VERBATIM)
    else()
        message(WARNING "Audio needs the Microsoft Visual C++ 2012 x86 redistributable.")
    endif()
endif()

if(WINDOWS)
    # ????????????????????????????????????????????? CMAKE_CFG_INTDIR???VS ?????? $(Configuration)??????
    # ??? CMake 4.x ??????????????????????????? add_custom_command ??? Resources ?????? exe ?????????
    set(APP_RES_DIR "${CMAKE_BINARY_DIR}/bin/${APP_NAME}/$<CONFIG>/Resources")
    add_custom_command(TARGET ${APP_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${APP_RES_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${GAME_RES_FOLDER}" "${APP_RES_DIR}"
        COMMENT "Copying resources to ${APP_RES_DIR}"
    )
elseif(LINUX)
    cocos_get_resource_path(APP_RES_DIR ${APP_NAME})
    cocos_copy_target_res(${APP_NAME} LINK_TO ${APP_RES_DIR} FOLDERS ${GAME_RES_FOLDER})
endif()
