%define _unpackaged_files_terminate_build 1

Name: yamusic
Version: 0.19.0
Release: alt1

Summary: Yandex Music desktop client
Group: Sound
License: GPL-3.0-only
Url: https://github.com/andfriden/YaMusic
VCS: https://github.com/andfriden/YaMusic.git

Packager: Igor Murzich <imurzich@gmail.com>

Source: %name-%version.tar

BuildRequires(pre): rpm-macros-cmake
BuildRequires: cmake gcc-c++ ninja-build pkg-config rpm-macros-cmake
BuildRequires: qt6-base-devel qt6-declarative-devel qt6-multimedia-devel qt6-svg-devel qt6-tools-devel
BuildRequires: libtag-devel libsecret-devel

Requires: qt6-declarative
# QML-модули встроены в бинарник, поэтому rpm их не видит: перечисляем
# пакеты с плагинами импортов из QML явно.
Requires: libqt6-qml
Requires: libqt6-quick
Requires: libqt6-quickcontrols2
Requires: libqt6-quickcontrols2basic
Requires: libqt6-quickdialogs2
Requires: libqt6-quickeffects
Requires: libqt6-quicklayouts
Requires: libqt6-quickshapes
Requires: libqt6-labsplatform
Requires: libqt6-multimediaquick
Requires: libqt6-quicktemplates2

%description
YaMusic is an unofficial desktop client for Yandex Music built with C++20,
Qt 6 and QML.

Features include OAuth authorization, search, personal recommendations and
"My Wave", playlists and likes, podcasts, lyrics, audio quality and output
device selection, sleep timer, tray integration, proxy support and crash
reports.

%prep
%setup

%build
%cmake \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_WITH_QT_DEPLOYMENT=OFF

%cmake_build

%install
%cmake_install

%files
%doc CHANGELOG.md README.md LICENSE
%_bindir/yamusic
%_datadir/applications/YaMusic.desktop
%_datadir/icons/hicolor/scalable/apps/yamusic.svg

%changelog
* Sat Dec 19 2026 Igor Murzich <imurzich@gmail.com> 0.19.0-alt1
- Initial build for ALT Linux
