ALLEGRO_VERSION=5.0.10
MINGW_VERSION=4.7.0
FOLDER=C:

FOLDER_NAME=\allegro-$(ALLEGRO_VERSION)-mingw-$(MINGW_VERSION)
PATH_ALLEGRO=$(FOLDER)$(FOLDER_NAME)
LIB_ALLEGRO=\lib\liballegro-$(ALLEGRO_VERSION)-monolith-mt.a
INCLUDE_ALLEGRO=\include

all: seaquest_v0.exe

seaquest_v0.exe: seaquest_v0.o
	gcc -o seaquest_v0.exe seaquest_v0.o $(PATH_ALLEGRO)$(LIB_ALLEGRO)

seaquest_v0.o: seaquest_v0.c
	gcc -I $(PATH_ALLEGRO)$(INCLUDE_ALLEGRO) -c seaquest_v0.c		

	
	
clean:
	del seaquest_v0.o 
	del seaquest_v0.exe
