# Builds tools from one of Apple's collections, each of which is a directory of C files. For the script of a recipe:
# tool <directory> [options...] builds one with its manual, and DIR=usr/sbin puts it somewhere other than in usr/bin.
# SOURCES names the files if not all belong to it.
tool() {
    local name=$(basename "$1") source="${COOKBOOK_SOURCE}/$1" page
    mkdir -p "${COOKBOOK_STAGE}/${DIR:=usr/bin}"
    ${CC} -w -Os -Wno-error={int-conversion,implicit-function-declaration} -I"$source" ${CPPFLAGS} \
        -idirafter "${SDKROOT}/usr/local/include" ${SOURCES:-"$source"/*.c} ${LDFLAGS} "${@:2}" -o "${COOKBOOK_STAGE}/$DIR/$name"
    for page in "$source"/*.[1-8]; do
        [ ! -e "$page" ] || install -Dm644 "$page" -t "${COOKBOOK_STAGE}/usr/share/man/man${page##*.}"
    done
}
# names <tool> <names...> gives one of them more names.
names() {
    local name
    for name in "${@:2}"; do ln -s "$1" "${COOKBOOK_STAGE}/${DIR:-usr/bin}/$name"; done
}
