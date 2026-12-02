cmake_minimum_required(VERSION 3.16)
project(BoardGameRental LANGUAGES CXX)

find_package(PostgreSQL REQUIRED)

add_executable(board_game_rental
    src/main.cpp
    src/domain/models.cpp
    src/repository/postgres_repository.cpp
    src/cli/console.cpp
)

target_compile_features(board_game_rental PRIVATE cxx_std_17)
target_include_directories(board_game_rental PRIVATE src)
target_link_libraries(board_game_rental PRIVATE PostgreSQL::PostgreSQL)

if(MSVC)
    target_compile_options(board_game_rental PRIVATE /utf-8)
endif()