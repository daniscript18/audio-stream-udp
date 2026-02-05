cmake_minimum_required(VERSION 3.16)
project(audio_stream CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt (Widgets) + moc automático
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

# Dependencies from vcpkg
find_package(portaudio CONFIG REQUIRED)
find_package(Opus CONFIG REQUIRED)

# Qt5 from offline install (CMAKE_PREFIX_PATH)
find_package(Qt5 REQUIRED COMPONENTS Widgets Core)

# ---------- Common library ----------
add_library(common
  src/common/net.cpp
)
target_include_directories(common PUBLIC src)

# ---------- Console apps ----------
add_executable(server src/server/main_server.cpp)
target_link_libraries(server PRIVATE common portaudio Opus::opus)

add_executable(client src/client/main_client.cpp)
target_link_libraries(client PRIVATE common portaudio Opus::opus)

# ---------- GUI common ----------
add_library(gui_common
  src/gui/common/audio_devices.cpp
)
target_include_directories(gui_common PUBLIC src)
target_link_libraries(gui_common PRIVATE Qt5::Core portaudio)

# ---------- Server GUI ----------
add_executable(server_gui WIN32
  src/gui/server/main_server_gui.cpp
  src/gui/server/server_window.cpp
  src/gui/server/server_worker.cpp
)
target_include_directories(server_gui PRIVATE src)
target_link_libraries(server_gui PRIVATE Qt5::Widgets gui_common common portaudio Opus::opus)

# ---------- Client GUI ----------
add_executable(client_gui WIN32
  src/gui/client/main_client_gui.cpp
  src/gui/client/client_window.cpp
  src/gui/client/client_worker.cpp
)
target_include_directories(client_gui PRIVATE src)
target_link_libraries(client_gui PRIVATE Qt5::Widgets gui_common common portaudio Opus::opus)
