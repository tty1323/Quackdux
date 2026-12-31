#!/bin/bash
# Builds one release package. Run it inside a clean container of the target distro:
#
#   podman run --rm -v "$PWD/packaging:/packaging:ro" -v "$PWD/out:/out" \
#       debian:trixie bash /packaging/release.sh deb main debian13
#
# Arguments: deb, rpm or arch; the branch, tag or commit; a name for the distro.
set -euo pipefail

kind=$1 ref=$2 distro=${3:-}
repo=https://github.com/tty1323/Quackdux
version=0.3.0
jobs=${JOBS:-4}
libs_deb="build-essential cmake pkg-config git libgtk-3-dev libwebkit2gtk-4.1-dev libayatana-appindicator3-dev libwnck-3-dev libpipewire-0.3-dev libpulse-dev libx11-dev libxi-dev libxtst-dev"
libs_rpm="gcc-c++ make cmake pkgconf-pkg-config git rpm-build gtk3-devel webkit2gtk4.1-devel libappindicator-gtk3-devel libwnck3-devel pipewire-devel pulseaudio-libs-devel libX11-devel libXi-devel libXtst-devel"

# DOWNLOAD_LIMIT (KB/s) keeps the download from taking the whole connection
limit=${DOWNLOAD_LIMIT:-0}

if [ "$kind" = arch ]; then
    if [ "$limit" != 0 ]; then
        sed -i "s|^\[options\]|[options]\nXferCommand = /usr/bin/curl -L -C - -f --limit-rate ${limit}K -o %o %u|" /etc/pacman.conf
    fi
    pacman -Syu --noconfirm --needed base-devel git cmake ninja gtk3 webkit2gtk-4.1 libappindicator libwnck3 \
        pipewire libpulse libx11 libxi libxtst ffmpeg yt-dlp
    useradd -m builder
    install -d -o builder /tmp/work
    cp /packaging/arch/PKGBUILD /tmp/work/
    chown builder /tmp/work/PKGBUILD
    cd /tmp/work
    su builder -c "MAKEFLAGS=-j$jobs CMAKE_BUILD_PARALLEL_LEVEL=$jobs QUACKDUX_REPO='$repo.git#commit=$(git ls-remote $repo.git "$ref" | cut -f1)' makepkg --nodeps"
    cp "$(ls quackdux-git-[0-9]*.pkg.tar.zst)" /out/
    exit
fi

if [ "$kind" = deb ]; then
    export DEBIAN_FRONTEND=noninteractive
    opts=()
    [ "$limit" != 0 ] && opts=(-o "Acquire::http::Dl-Limit=$limit")
    apt-get "${opts[@]}" update -qq
    apt-get "${opts[@]}" install -y -qq --no-install-recommends $libs_deb ca-certificates dpkg-dev >/dev/null
else
    opts=()
    [ "$limit" != 0 ] && opts=("--setopt=throttle=${limit}k")
    dnf "${opts[@]}" install -y -q $libs_rpm
fi

git clone -q --recursive "$repo" /tmp/quackdux
cd /tmp/quackdux
git checkout -q "$ref"
git submodule update -q --init --recursive
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j"$jobs"

root=/tmp/pkg
DESTDIR=$root cmake --install build >/dev/null
# Development files that the bundled libraries also install
rm -rf $root/opt/quackdux/include $root/opt/quackdux/share
strip --strip-unneeded $root/opt/quackdux/quackdux-$version
install -d $root/usr/bin
ln -s /opt/quackdux/quackdux $root/usr/bin/quackdux

if [ "$kind" = deb ]; then
    mkdir -p debian && printf 'Source: quackdux\n' >debian/control
    linked=$(dpkg-shlibdeps -O $root/opt/quackdux/quackdux-$version 2>/dev/null | sed 's/^shlibs:Depends=//')
    install -d $root/DEBIAN
    cat >$root/DEBIAN/control <<EOF
Package: quackdux
Version: $version
Section: sound
Priority: optional
Architecture: amd64
Maintainer: Trento <tty01@tutamail.com>
Depends: $linked, libwnck-3-0, libpipewire-0.3-0, libpulse0, ffmpeg, yt-dlp
Recommends: gstreamer1.0-plugins-good, gstreamer1.0-libav, pulseaudio-utils
Homepage: $repo
Description: Linux soundboard, a modified version of Soundux
 Plays sounds through your apps' microphone.
EOF
    dpkg-deb --root-owner-group --build $root "/out/quackdux_${version}_${distro}_amd64.deb"
else
    cat >/tmp/quackdux.spec <<EOF
Name: quackdux
Version: $version
Release: 1
Summary: Linux soundboard, a modified version of Soundux
License: GPL-3.0-or-later
URL: $repo
Requires: /usr/bin/ffmpeg /usr/bin/yt-dlp libwnck3 pipewire-libs pulseaudio-libs
Recommends: gstreamer1-plugins-good gstreamer1-plugin-libav pulseaudio-utils
%global debug_package %{nil}
%global __brp_check_rpaths %{nil}

%description
Plays sounds through your apps' microphone.

%install
cp -a $root/. %{buildroot}/

%files
/opt/quackdux
/usr/bin/quackdux
/usr/share/applications/quackdux.desktop
/usr/share/pixmaps/quackdux.png
EOF
    rpmbuild -bb --quiet /tmp/quackdux.spec
    cp "$(ls ~/rpmbuild/RPMS/x86_64/*.rpm)" "/out/quackdux-${version}-1.${distro}.x86_64.rpm"
fi
