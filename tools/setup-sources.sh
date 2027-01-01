#!/bin/bash
# setup-sources.sh: fetch every upstream source at the version this project was tested with,
# apply patches/ and install the Espressif compiler. Safe to run again: finished parts are skipped.
set -e -o pipefail
W=$(cd "$(dirname "$0")/.." && pwd); mkdir -p "$W"/{src,dl/kernel,dl/user,build,logs}; cd "$W"

pin() { # dir url commit
	[ "$(git -C "src/$1" rev-parse HEAD 2>/dev/null)" = "$3" ] && [ -f "src/$1/.git/index" ] && return
	[ -e "src/$1" ] && ! [ -f "src/$1/.pinning" ] && { echo "src/$1 exists at another commit: leaving it alone"; return; }
	mkdir -p "src/$1"; touch "src/$1/.pinning"
	# The remote must exist: ESP-IDF's submodule URLs are relative to it
	[ -d "src/$1/.git" ] || { git -C "src/$1" init -q; git -C "src/$1" remote add origin "$2"; }
	git -C "src/$1" fetch -q --depth 1 "$2" "$3"; git -C "src/$1" checkout -q FETCH_HEAD; rm "src/$1/.pinning"; echo "$1 ok"
}
tarball() { # file url sha256
	[ -f "$1" ] || { curl -fL --retry 3 -sS -o "$1.part" "$2"; mv "$1.part" "$1"; }
	echo "$3  $1" | sha256sum -c -
}
patched() { # dir tarball patches: unpack and patch aside, so that a half-done tree is never used
	[ -e "src/$1" ] && return
	rm -rf "src/.$1.tmp"; mkdir "src/.$1.tmp"; tar -xf "$2" -C "src/.$1.tmp" --strip-components=1
	for p in "$3"/*.patch; do patch -d "src/.$1.tmp" -p1 -s < "$p"; done; mv "src/.$1.tmp" "src/$1"; echo "$1 ok"
}
J=https://github.com/jcmvbkbc; pids=()
pin crosstool-NG   $J/crosstool-NG    bec302a0d3a095521d9c3bccd741b6466becdee0 & pids+=($!)
pin dynconfig-orig $J/xtensa-dynconfig 6615c332f41ab2169bd68ff289c351181251a6fc & pids+=($!)
pin config-esp32s3 $J/config-esp32s3  f595d8653421eedced6bbe8f7822783d2fe2716d & pids+=($!)
pin cramfs-tools   https://github.com/npitre/cramfs-tools a95eecbf899479f8b3d65fb2822c5b7cbcdacfdd & pids+=($!)
pin esp-idf        https://github.com/espressif/esp-idf   90072eb93770b5edeea9fe97456a240fc71645fd & pids+=($!)
{ tarball dl/user/busybox-1.37.0.tar.bz2 https://busybox.net/downloads/busybox-1.37.0.tar.bz2 3311dff32e746499f4df0d5df04d7eb396382d7e108bb9250e7b519b837043a4
  patched busybox dl/user/busybox-1.37.0.tar.bz2 patches/busybox; } & pids+=($!)
{ tarball dl/kernel/linux-7.4.tar.xz https://cdn.kernel.org/pub/linux/kernel/v7.x/linux-7.4.tar.xz 59e4a4492710120c2bbbb4308a230137d40e5c3addfda656ef443153f02c5db6
  patched linux-7.4 dl/kernel/linux-7.4.tar.xz patches/linux; } & pids+=($!)
for p in "${pids[@]}"; do wait "$p"; done

[ -x src/cramfs-tools/mkcramfs ] || make -s -C src/cramfs-tools mkcramfs

# ESP-IDF checks for submodules even of components that the loader leaves out. OpenThread is not needed
git -C src/esp-idf config -f .gitmodules --get-regexp 'path$' | awk '{print $2}' | grep -v openthread |
	xargs git -C src/esp-idf submodule update -q --init --depth 1 --jobs 4

export IDF_PATH=$W/src/esp-idf IDF_TOOLS_PATH=$W/tools/espressif
python3 "$IDF_PATH/tools/idf_tools.py" --non-interactive install --targets=esp32s3 xtensa-esp-elf esp-rom-elfs cmake ninja
[ -d tools/espressif/python_env ] || python3 "$IDF_PATH/tools/idf_tools.py" --non-interactive install-python-env
[ -x tools/venv/bin/esptool ] || { python3 -m venv tools/venv; tools/venv/bin/pip -q install -r tools/requirements.txt; }
echo SOURCES_READY
