cmake_minimum_required(VERSION 3.15)

project(BNN_V1 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Logique du jeu, partagée par le client et le serveur
add_library(BNN_jeu_V1 STATIC BNN_jeu_V1.c BNN_jeu_V1.h)
target_include_directories(BNN_jeu_V1 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(BNN_client_V1  BNN_client_V1.c)
add_executable(BNN_serveur_V1 BNN_serveur_V1.c)

target_link_libraries(BNN_client_V1  PRIVATE BNN_jeu_V1)
target_link_libraries(BNN_serveur_V1 PRIVATE BNN_jeu_V1)

target_compile_options(BNN_jeu_V1     PRIVATE -Wall -Wextra)
target_compile_options(BNN_client_V1  PRIVATE -Wall -Wextra)
target_compile_options(BNN_serveur_V1 PRIVATE -Wall -Wextra)

set_target_properties(BNN_client_V1 BNN_serveur_V1 PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../../cmp/V1)
