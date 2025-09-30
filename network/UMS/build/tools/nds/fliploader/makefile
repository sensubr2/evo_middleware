FLIPLOADER_BIN=$(OUTPUTDIR)/fliploader

all: $(FLIPLOADER_BIN)

clean:
	rm $(FLIPLOADER_BIN)

$(FLIPLOADER_BIN): fliploader.c
	gcc -o $@ $< -lrt -ldl -m32 -ggdb