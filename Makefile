.PHONY: all probes plugin

all:
	./scripts/build.sh all

probes:
	./scripts/build.sh probes

plugin:
	./scripts/build.sh plugin
