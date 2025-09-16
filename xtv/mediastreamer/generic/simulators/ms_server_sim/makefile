CC=g++
#CFLAGS=-c -Wall
LDFLAGS=
SOURCES= main.cpp socketprog.cpp
EXECUTABLE=ms_server_sim

all: $(SOURCES) $(EXECUTABLE)

$(EXECUTABLE): 
	$(CC) $(LDFLAGS) -pthread $(SOURCES) -o $@

