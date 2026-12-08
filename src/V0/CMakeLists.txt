cmake_minimum_required(VERSION 3.15)

project(BNN_V0 C)

# Pour l'instant le serveur ne dépend pas de BNN_jeu_V0
# add_library(BNN_jeu_V0 STATIC src/V0/BNN_jeu_V0.h)

add_executable(BNN_client_V0  ./BNN_client_V0.c  ./BNN_jeu_V0.c)
add_executable(BNN_serveur_V0 ./BNN_serveur_V0.c ./BNN_jeu_V0.c)

# Pour l'instant le serveur ne dépend pas de BNN_jeu_V0
# target_link_libraries(BNN_client_V0  BNN_jeu_V0)
# target_link_libraries(BNN_serveur_V0 BNN_jeu_V0)

set_target_properties(BNN_client_V0 BNN_serveur_V0 PROPERTIES 
	RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../../cmp/V0)
