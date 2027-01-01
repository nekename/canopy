# Host entry points; everything else runs inside the container.
PODMAN ?= podman
# The image to build or run: server or desktop
IMAGE ?= server
RUN = $(PODMAN) run --rm --security-opt label=disable -v "$(CURDIR)":/canopy -v canopy-build:/build

.PHONY: image kernel kexts libsystem packages run container clean

# Bootable image, out/server.img or out/desktop.img
image: packages
	$(RUN) canopy image/build.sh $(IMAGE)

kernel: container
	$(RUN) canopy packages/kernel/build.sh

kexts: kernel
	$(RUN) canopy packages/kexts/build.sh

libsystem: kernel
	$(RUN) canopy packages/libsystem/build.sh
	$(RUN) canopy packages/libsystem/locales.sh

# All packages of the image, or only those in PACKAGES. The repository is out/repo.
packages: kexts libsystem
	$(RUN) canopy packages/build.sh $(or $(PACKAGES),--filesystem=/canopy/packages/$(IMAGE).toml)

# Boot the image in QEMU; press Ctrl-A X to quit. With IMAGE=desktop, its display is at vnc://localhost:5900.
run:
	$(RUN) -it $(if $(filter desktop,$(IMAGE)),-p 127.0.0.1:5900:5900) -e IMAGE=$(IMAGE) canopy image/qemu.sh

container:
	$(PODMAN) build -t canopy -f container/Containerfile .

clean:
	-$(PODMAN) volume rm canopy-build
	rm -rf out
