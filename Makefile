# Makefile

CC = gcc
CFLAGS = -D_GNU_SOURCE `pkg-config --cflags gtk+-3.0` -pthread -g
LDFLAGS = `pkg-config --libs gtk+-3.0` -lcurl -ljson-c -lhamlib -lm -pthread
SOURCES = main.c globals.c utils.c fetch.c pota.c sota.c ui.c config.c filter.c rig.c
OBJECTS = $(SOURCES:.c=.o)
EXECUTABLE = spota

all: $(EXECUTABLE)

$(EXECUTABLE): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)

.c.o:
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJECTS) $(EXECUTABLE) *~ out grok.zip

appimage:
	bash ~/pkg2appimage/pkg2appimage Recipe.yml

.PHONY: all clean
