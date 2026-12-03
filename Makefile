.PHONY: all upload build monitor

all: upload monitor

upload:
	pio run -t upload

build:
	pio run

monitor:
	pio device monitor
