cmake_minimum_required(VERSION 3.15)

project(BNN_V0 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Logique du jeu, partagée par le client et le serveur
add_library(BNN_jeu_V0 STATIC BNN_jeu_V0.c BNN_jeu_V0.h)
target_include_directories(BNN_jeu_V0 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(BNN_client_V0  BNN_client_V0.c)
add_executable(BNN_serveur_V0 BNN_serveur_V0.c)

target_link_libraries(BNN_client_V0  PRIVATE BNN_jeu_V0)
target_link_libraries(BNN_serveur_V0 PRIVATE BNN_jeu_V0)

target_compile_options(BNN_jeu_V0     PRIVATE -Wall -Wextra)
target_compile_options(BNN_client_V0  PRIVATE -Wall -Wextra)
target_compile_options(BNN_serveur_V0 PRIVATE -Wall -Wextra)

set_target_properties(BNN_client_V0 BNN_serveur_V0 PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../../cmp/V0)
