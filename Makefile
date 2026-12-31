# Host entry points; everything else runs inside the container.
PODMAN ?= podman
RUN = $(PODMAN) run --rm --security-opt label=disable -v "$(CURDIR)":/canopy -v canopy-build:/build

.PHONY: image kernel kexts libsystem packages run container clean

# Bootable image, out/boot.img
image: packages
	$(RUN) canopy boot/build.sh

kernel: container
	$(RUN) canopy packages/kernel/build.sh

kexts: kernel
	$(RUN) canopy packages/kexts/build.sh

libsystem: kernel
	$(RUN) canopy packages/libsystem/build.sh
	$(RUN) canopy packages/libsystem/locales.sh

# All packages of the image, or only those in PACKAGES. The repository is out/repo.
packages: kexts libsystem
	$(RUN) canopy packages/build.sh $(PACKAGES)

# Boot the image in QEMU; press Ctrl-A X to quit.
run:
	$(RUN) -it canopy boot/qemu.sh

container:
	$(PODMAN) build -t canopy -f container/Containerfile .

clean:
	-$(PODMAN) volume rm canopy-build
	rm -rf out
