# Host entry points; everything else runs inside the container.
PODMAN ?= podman
# The image to build or run: server or desktop
IMAGE ?= server
RUN = $(PODMAN) run --rm --security-opt label=disable -v "$(CURDIR)":/canopy -v canopy-build:/build -v canopy-keys:/keys

.PHONY: image kernel kexts libsystem packages publish run website publish-website container clean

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

# Copy the repository to PUBLISH, a folder that rsync can reach such as host:folder, with the list of packages last so that it never names one that is not there yet.
publish:
	$(if $(PUBLISH),,$(error Set PUBLISH to where the repository goes, such as host:folder))
	rsync -a --exclude=repo.toml out/repo/ $(PUBLISH)/
	rsync -a --delete-after out/repo/ $(PUBLISH)/

# Boot the image in QEMU; press Ctrl-A X to quit. With IMAGE=desktop, its display is at vnc://localhost:5900.
run:
	$(RUN) -it $(if $(filter desktop,$(IMAGE)),-p 127.0.0.1:5900:5900) -e IMAGE=$(IMAGE) canopy image/qemu.sh

# The website, out/website. It has a small container of its own; see docs/website.md.
website:
	$(PODMAN) build -t canopy-website - < website/Containerfile
	$(PODMAN) run --rm --security-opt label=disable -v "$(CURDIR)":/canopy canopy-website sh -c 'npm ci && npm run build'

# Publishes out/website on Cloudflare, which takes a token in CLOUDFLARE_API_TOKEN
publish-website:
	$(PODMAN) run --rm --security-opt label=disable -e CLOUDFLARE_API_TOKEN -v "$(CURDIR)":/canopy canopy-website npx wrangler deploy

container:
	$(PODMAN) build -t canopy -f container/Containerfile .

clean:
	-$(PODMAN) volume rm canopy-build
	rm -rf out
