cmake_minimum_required(VERSION 3.20)
project(MyApp)

set(CMAKE_CXX_STANDARD 17)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(wxWidgets REQUIRED COMPONENTS core base)
find_package(Boost REQUIRED)
find_package(Threads REQUIRED)
include(${wxWidgets_USE_FILE})

add_executable(MyApp MACOSX_BUNDLE main.cpp 
        GUIFrame.cpp 
        GUIFrame.h 
        NetworkingFrame.cpp 
        NetworkingFrame.h 
        fileManipulation.cpp 
        fileManipulation.h
    )
    

target_link_libraries(MyApp PRIVATE ${wxWidgets_LIBRARIES} Boost::headers)
