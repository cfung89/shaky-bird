.PHONY: all build monitor

all: build monitor

build:
	pio run -t upload

monitor:
	pio device monitor
