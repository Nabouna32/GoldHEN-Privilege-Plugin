.PHONY: all probes plugin

all: probes

probes:
	bash ./scripts/build-probes.sh

plugin:
	bash ./scripts/build-plugin.sh