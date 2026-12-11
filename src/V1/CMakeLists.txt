cmake_minimum_required(VERSION 3.15)

project(BNN_V1 C)

# Pour l'instant le serveur ne dépend pas de BNN_jeu_V1
# add_library(BNN_jeu_V1 STATIC src/V1/BNN_jeu_V1.h)

add_executable(BNN_client_V1  ./BNN_client_V1.c  ./BNN_jeu_V1.c)
add_executable(BNN_serveur_V1 ./BNN_serveur_V1.c ./BNN_jeu_V1.c)

# Pour l'instant le serveur ne dépend pas de BNN_jeu_V1
# target_link_libraries(BNN_client_V1  BNN_jeu_V1)
# target_link_libraries(BNN_serveur_V1 BNN_jeu_V1)

set_target_properties(BNN_client_V1 BNN_serveur_V1 PROPERTIES 
	RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../../cmp/V1)
