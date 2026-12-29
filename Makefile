# Host entry points; everything else runs inside the container.
PODMAN ?= podman
RUN = $(PODMAN) run --rm --security-opt label=disable -v "$(CURDIR)":/canopy -v canopy-build:/build

.PHONY: kernel container clean

kernel: container
	$(RUN) canopy kernel/build.sh

container:
	$(PODMAN) build -t canopy -f container/Containerfile .

clean:
	-$(PODMAN) volume rm canopy-build
	rm -rf out
