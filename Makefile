.PHONY: all probes plugin

all: plugin

probes:
	bash ./scripts/build-probes.sh

plugin:
	bash ./scripts/build-plugin.sh