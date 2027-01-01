# Builds one of the Rust projects of the desktop and installs it as its Makefile or justfile says, or just the program if
# it has neither. Arguments are for cargo. For the script of a recipe, after DYNAMIC_INIT. PACKAGES can name members of the
# workspace to build one by one, for when the features of one must not apply to the others.
rsync -a --delete "${COOKBOOK_SOURCE}/" ./
# This asks for a particular release of Rust.
rm -f rust-toolchain.toml
/canopy/patches/crates.sh "$PWD"
export CARGO_PROFILE_RELEASE_LTO=thin
for package in ${PACKAGES:-""}; do
    "${COOKBOOK_CARGO}" build --release --offline ${package:+-p "$package"} "$@"
done
# These expect the programs where Cargo puts them without cross-compiling.
rm -r "${CARGO_TARGET_DIR}/release"
ln -s "${TARGET}/release" "${CARGO_TARGET_DIR}/release"
if [ -e Makefile ]; then
    make DESTDIR="${COOKBOOK_STAGE}" install
elif grep -qs '^prefix' [Jj]ustfile; then
    just rootdir="${COOKBOOK_STAGE}" prefix=/usr install
elif [ -e justfile ]; then
    just rootdir="${COOKBOOK_STAGE}" install
else
    install -Dm755 "${CARGO_TARGET_DIR}/release/$(basename "${COOKBOOK_RECIPE}")" -t "${COOKBOOK_STAGE}/usr/bin"
fi
# Together, the programs would otherwise take up a lot of space.
rm -r vendor "${CARGO_TARGET_DIR}"
