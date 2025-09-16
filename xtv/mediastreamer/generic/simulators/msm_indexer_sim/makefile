IDIR=inc
SDIR=src
ODIR=obj
_OBJ=msm_indexer_sim.o main.o

_DEPS = msm_indexer_sim.hpp
DEPS = $(patsubst %,$(IDIR)/%,$(_DEPS))

OBJ = $(patsubst %,$(ODIR)/%,$(_OBJ))
$(ODIR)/%.o: $(SDIR)/%.c* $(DEPS) 
	$(CXX) -c -o $@ $< $(CPPFLAGS)

CXX=g++
CPPFLAGS += -I$(IDIR) -Wall -g -DMSM_INDEXER_SIM_LOCAL_TEST#predefined flags for both gcc and g++
TARGET=msm_indexer
FLAGS=-Wall -g
INC=
LIB=-lpthread
CPPINCLUDES+= ../msm_indexer_sim/inc

$(TARGET): make_obj_dir $(OBJ)
	$(CXX) $(FLAGS) $(OBJ) $(INC) $(LIB) -o$(TARGET)


all: $(TARGET)	

make_obj_dir:
	mkdir -p $(ODIR)


clean:
	rm -f $(TARGET) $(OBJ)
	rm -rf $(ODIR)