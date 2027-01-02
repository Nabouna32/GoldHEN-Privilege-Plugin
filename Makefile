.PHONY: all probes probes-v109 plugin

all: plugin

probes:
	bash ./scripts/build-probes.sh

plugin:
	bash ./scripts/build-plugin.sh

probes-v109:
	PROBE_SERIES=109 PROBE_VERSION=01.09 PROBE_SOURCE=probe_optical_navigation.c PROBE_KEY=optical_navigation PROBE_REPORT_PREFIX=optical_navigation PROBE_LABEL_OFF=GHPRPLAIN0900000 PROBE_LABEL_ON=GHPRSDK090000000 bash ./scripts/build-probes.sh
