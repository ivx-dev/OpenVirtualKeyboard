project(OpenVirtualKeyboardProj)
cmake_minimum_required(VERSION 3.20)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

set(CXX_STANDARD 17)


    set(PROJECT_ADD_RESOURCES qt_add_resources)

find_package(Qt6 COMPONENTS Quick Core Gui GuiPrivate QuickPrivate REQUIRED)

cmake_language(CALL ${PROJECT_ADD_RESOURCES} KEYBOARD_LIBRARY_RESOURCES ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/qml.qrc)


add_library(OpenVirtualKeyboard SHARED
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/commonpositioner.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/injectedkeyboardpositioner.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/key.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyalternativespreview.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardcreator.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardlayoutmodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardlayoutsprovider.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardstyle.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardwindowpositioner.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keypressinterceptor.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keypreview.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/openvirtualkeyboardinputcontext.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/openvirtualkeyboardplugin.cpp
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/utils.cpp

    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/abstractpositioner.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/commonpositioner.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/injectedkeyboardpositioner.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/key.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyalternativespreview.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardcreator.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardlayoutmodel.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardlayoutsprovider.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardlayouttype.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardstyle.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keyboardwindowpositioner.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keypressinterceptor.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/keypreview.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/loggingcategory.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/openvirtualkeyboardinputcontext.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/openvirtualkeyboardplugin.h
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard/utils.h

    ${KEYBOARD_LIBRARY_RESOURCES}
)

target_include_directories(
    OpenVirtualKeyboard
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/OpenVirtualKeyboard
)
set_target_properties(OpenVirtualKeyboard
    PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/platforminputcontexts
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/platforminputcontexts
)

target_link_libraries(OpenVirtualKeyboard PRIVATE Qt6::Core Qt6::Quick Qt6::Gui Qt6::GuiPrivate Qt6::QuickPrivate)

# Installed for a target (the recipe): the plugin and its languages' layouts in Qt's own plugin folder
# (platforminputcontexts/, where the plugin looks for layouts/ beside itself). The build tree gets the same
# layouts beside the built plugin, for its tests.
set(OVK_INSTALL_DIR "${QT6_INSTALL_PLUGINS}/platforminputcontexts" CACHE PATH "where the plugin is installed")
install(TARGETS OpenVirtualKeyboard LIBRARY DESTINATION "${OVK_INSTALL_DIR}" RUNTIME DESTINATION "${OVK_INSTALL_DIR}")
install(DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/layouts/ DESTINATION "${OVK_INSTALL_DIR}/layouts")
add_custom_command(TARGET OpenVirtualKeyboard POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_LIST_DIR}/layouts ${CMAKE_BINARY_DIR}/platforminputcontexts/layouts VERBATIM)

# The voice key's test (an application with a field; offscreen): cmake -DOVK_TESTS=ON, then ctest.
option(OVK_TESTS "Build and run the keyboard's tests" OFF)
if(OVK_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Qml Test)
    add_executable(tst_voice tests/tst_voice.cpp)
    target_link_libraries(tst_voice PRIVATE Qt6::Gui Qt6::Quick Qt6::Qml Qt6::Test)
    add_test(NAME voice COMMAND tst_voice ${CMAKE_CURRENT_LIST_DIR}/tests/voice.qml ${CMAKE_BINARY_DIR}/voice.png)
    add_executable(tst_layouts tests/tst_layouts.cpp)
    target_link_libraries(tst_layouts PRIVATE Qt6::Gui Qt6::Quick Qt6::Qml Qt6::Test)
    add_test(NAME layouts COMMAND tst_layouts ${CMAKE_CURRENT_LIST_DIR}/tests/voice.qml ${CMAKE_CURRENT_LIST_DIR})
    find_package(Qt6 QUIET COMPONENTS WebEngineQuick)
    if(TARGET Qt6::WebEngineQuick) # the voice key in a web page
        add_executable(tst_web tests/tst_web.cpp)
        target_link_libraries(tst_web PRIVATE Qt6::Gui Qt6::Quick Qt6::Qml Qt6::Test Qt6::WebEngineQuick)
        add_test(NAME web COMMAND tst_web ${CMAKE_CURRENT_LIST_DIR}/tests/web.qml)
        set_tests_properties(web PROPERTIES ENVIRONMENT
            "QT_PLUGIN_PATH=${CMAKE_BINARY_DIR};QT_IM_MODULE=openvirtualkeyboard;QT_QPA_PLATFORM=offscreen;QTWEBENGINE_CHROMIUM_FLAGS=--disable-gpu")
    endif()
    set_tests_properties(voice layouts PROPERTIES ENVIRONMENT
        "QT_PLUGIN_PATH=${CMAKE_BINARY_DIR};QT_IM_MODULE=openvirtualkeyboard;QT_QPA_PLATFORM=offscreen")
endif()
