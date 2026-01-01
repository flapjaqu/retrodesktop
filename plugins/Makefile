# Makefile for Win3.1 WM Plugins

CC = gcc
CFLAGS = -Wall -Wextra -fPIC -shared -O2
LDFLAGS = -lX11

PLUGINS = sample_plugin.so

.PHONY: all clean install

all: $(PLUGINS)

%.so: %.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f $(PLUGINS)

install: $(PLUGINS)
	mkdir -p ~/.config/win31wm/plugins
	cp $(PLUGINS) ~/.config/win31wm/plugins/

uninstall:
	rm -f ~/.config/win31wm/plugins/sample_plugin.so
