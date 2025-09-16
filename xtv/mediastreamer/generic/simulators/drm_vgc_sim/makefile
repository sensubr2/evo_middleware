DRM_IDIR=drm_inc
DRM_LOCALIDIR=drm_local_inc
IDIR=inc
SDIR=src
ODIR=obj
_OBJ=drm_sim_server.o drm_sim_client.o vgc_drm_content_proxy.o main.o

_DEPS = drm_sim_server.hpp drm_sim_client.hpp drm_sim_common.h
DEPS = $(patsubst %,$(IDIR)/%,$(_DEPS))

_DRM_LOCAL_DEPS = vgc_drm.h
_DRM_DEPS = vgc_drm_content.h
DRM_DEPS = $(patsubst %,$(DRM_IDIR)/%,$(_DRM_DEPS)) $(patsubst %,$(DRM_LOCALIDIR)/%,$(_DRM_LOCAL_DEPS)) 
$(warning DRM_DEPS=$(DEPS)) 
OBJ = $(patsubst %,$(ODIR)/%,$(_OBJ))


$(ODIR)/%.o: $(SDIR)/%.c* $(DEPS) $(DRM_DEPS)
	$(CXX) -c -o $@ $< $(CPPFLAGS)

CXX=g++
CPPFLAGS += -I$(IDIR) -I$(DRM_IDIR) -I$(DRM_LOCALIDIR) -Wall -g -DLOCAL_TEST#predefined flags for both gcc and g++
TARGET=drm
FLAGS=-Wall -g
INC=
LIB=-lpthread
CPPINCLUDES+= ../drm_vgc_sim/inc

$(TARGET): make_obj_dir $(OBJ)
	$(CXX) $(FLAGS) $(OBJ) $(INC) $(LIB) -o$(TARGET)


all: $(TARGET)	

make_obj_dir:
	mkdir -p $(ODIR)


clean:
	rm -f $(TARGET) $(OBJ)
	rm -rf $(ODIR)