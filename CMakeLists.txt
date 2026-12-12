cmake_minimum_required(VERSION 3.16)

project(FCAIBoardGames LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# moc / rcc are run automatically by CMake
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(GAME_SOURCES
    XO_Game.cpp
    Numerical_Game.cpp
    Memory_Game.cpp
    SUS_Game.cpp
    Misere_Game.cpp
    Diamond_Game.cpp
    FourInARow_Game.cpp
    FourByFour_Game.cpp
    Pyramid_Game.cpp
    FiveByFive_Game.cpp
    Word_Game.cpp
    Infinity_Game.cpp
)

set(GUI_SOURCES
    main.cpp
    MainWindow.cpp
    MainWindow.h
    GameCatalog.cpp
    GameCatalog.h
    GameSession.h
    resources.qrc
)

# WIN32 = a normal window program (no console window)
add_executable(BoardGames WIN32 ${GUI_SOURCES} ${GAME_SOURCES})
target_link_libraries(BoardGames PRIVATE Qt6::Widgets)

# The Word game needs dic.txt next to the program
add_custom_command(TARGET BoardGames POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/dic.txt $<TARGET_FILE_DIR:BoardGames>/dic.txt)
