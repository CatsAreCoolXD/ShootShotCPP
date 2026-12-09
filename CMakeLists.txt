cmake_minimum_required(VERSION 4.3)
project(ShootShot)

include(FetchContent)

set(CMAKE_CXX_STANDARD 20)
if(NOT CMAKE_PREFIX_PATH)
  set(CMAKE_PREFIX_PATH /home/dkooistra/Documenten/C++/CGGL/install)
endif()
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_CXX_FLAGS_RELEASE "-O3")

# CGGL
find_package(CGGL CONFIG REQUIRED)

add_executable(ShootShot 
        main.cpp

        game.h
        game.cpp

        gui.h
        gui.cpp

        audio.h
)

target_link_libraries(ShootShot
        PRIVATE
        CGGL::CGGL
)

if(WIN32)
  target_link_options(ShootShot PRIVATE -static -static-libgcc -static-libstdc++)
endif()
