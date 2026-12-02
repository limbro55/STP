cmake_minimum_required(VERSION 3.16)
project(BoardGameRental LANGUAGES CXX)

add_executable(board_game_rental
    src/main.cpp
    src/domain/models.cpp
)
target_compile_features(board_game_rental PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(board_game_rental PRIVATE /utf-8)
endif()