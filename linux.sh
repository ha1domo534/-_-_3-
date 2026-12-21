#!/usr/bin/env bash
# Собирает локальный проект и запускает его с отдельной демонстрационной базой.
set -euo pipefail
cd "$(dirname -- "$0")"
if [[ -r /etc/os-release ]]; then
    . /etc/os-release
fi
deps=(
    build-essential cmake ninja-build libgl-dev qt6-base-dev qt6-declarative-dev
    libqt6opengl6-dev libqt6sql6-sqlite qt6-qpa-plugins qt6-wayland
    qml6-module-qtqml qml6-module-qtqml-models qml6-module-qtqml-workerscript
    qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-layouts
    qml6-module-qtquick-controls qml6-module-qtquick-templates
)
check_system() {
    echo "Система — ${PRETTY_NAME:-$(uname -s)}"
    echo "Архитектура — $(uname -m)"
    echo 'Проект требует CMake 3.21 или новее, Qt 6.4 или новее и компилятор C++17.'
    for tool in g++ cmake ninja; do
        if command -v "$tool" >/dev/null; then
            "$tool" --version | sed -n '1p'
        else
            echo "Не найден $tool"
        fi
    done
    if command -v qmake6 >/dev/null; then
        echo "Qt — $(qmake6 -query QT_VERSION)"
    elif command -v pkg-config >/dev/null && pkg-config --exists Qt6Core; then
        echo "Qt — $(pkg-config --modversion Qt6Core)"
    else
        echo 'Не удалось определить версию Qt 6.'
    fi
    if command -v dpkg-query >/dev/null; then
        local missing=() p
        for p in "${deps[@]}"; do
            if ! dpkg-query -W -f='${Status}' "$p" 2>/dev/null | grep -q 'ok installed'; then
                missing+=("$p")
            fi
        done
        if (( ${#missing[@]} )); then
            echo "Из списка рекомендуемых пакетов Ubuntu отсутствуют ${missing[*]}"
        fi
    fi
    if [[ -z "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]]; then
        echo 'Графическая сессия не обнаружена. Для показа программы открой терминал на рабочем столе Ubuntu.'
    fi
}
install_ubuntu() {
    if [[ ${ID:-} != ubuntu ]] || ! command -v apt-get >/dev/null; then
        echo 'Этот вариант установки предназначен для Ubuntu. Для проверки запусти bash linux.sh check' >&2
        exit 1
    fi
    if ! dpkg --compare-versions "${VERSION_ID:-0}" ge 24.04; then
        echo 'В штатных репозиториях Ubuntu до 24.04 может не хватить Qt 6.4. См. LINUX.txt.' >&2
        exit 1
    fi
    local admin=()
    if (( EUID != 0 )); then admin=(sudo); fi
    "${admin[@]}" apt-get update
    "${admin[@]}" apt-get install "${deps[@]}"
}
build_project() {
    for tool in cmake ctest ninja; do
        command -v "$tool" >/dev/null || { echo "Не найден $tool. На Ubuntu 24.04 запусти bash linux.sh install" >&2; exit 1; }
    done
    cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DATTENDANCE_BUILD_TESTS=ON
    cmake --build build-linux --clean-first --parallel "${JOBS:-2}"
    ctest --test-dir build-linux --output-on-failure
    echo 'Программа собрана. Для запуска используй bash linux.sh demo'
}
run_demo() {
    local app=./build-linux/src/attendance
    if [[ ! -x "$app" ]]; then
        echo 'Сначала собери проект командой bash linux.sh build' >&2
        exit 1
    fi
    if [[ -z "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]]; then
        echo 'Запусти bash linux.sh demo из терминала на рабочем столе Ubuntu.' >&2
        exit 1
    fi
    mkdir -p data/exports
    export ATTENDANCE_DB_PATH="$PWD/data/demo.db"
    export ATTENDANCE_EXPORT_DIR="$PWD/data/exports"
    export ATTENDANCE_DEMO_DATA=1
    export QT_QUICK_BACKEND=software
    exec "$app"
}
case "${1:-all}" in
    check) check_system ;;
    install) install_ubuntu ;;
    build) build_project ;;
    demo) run_demo ;;
    all) build_project; run_demo ;;
    *) echo 'bash linux.sh [check|install|build|demo|all]' >&2; exit 2 ;;
esac
