# Host entry points; everything else runs inside the container.
PODMAN ?= podman
RUN = $(PODMAN) run --rm --security-opt label=disable -v "$(CURDIR)":/canopy -v canopy-build:/build

.PHONY: image kernel kexts libsystem corefoundation init userland run container clean

# Bootable image, out/boot.img
image: kexts init userland
	$(RUN) canopy boot/build.sh

kernel: container
	$(RUN) canopy kernel/build.sh

kexts: kernel
	$(RUN) canopy kexts/build.sh

libsystem: kernel
	$(RUN) canopy libsystem/build.sh
	$(RUN) canopy libsystem/locales.sh

corefoundation: libsystem
	$(RUN) canopy corefoundation/build.sh

init: corefoundation
	$(RUN) canopy init/build.sh

userland: corefoundation
	$(RUN) canopy userland/build.sh

# Boot the image in QEMU; press Ctrl-A X to quit.
run:
	$(RUN) -it canopy boot/qemu.sh

container:
	$(PODMAN) build -t canopy -f container/Containerfile .

clean:
	-$(PODMAN) volume rm canopy-build
	rm -rf out
