#!/usr/bin/env bash
# Сборка образа и запуск приложения в Docker на Linux с X11 или XWayland.
# Демонстрационные данные: ATTENDANCE_DEMO_DATA=1 ./scripts/run.sh
set -euo pipefail

cd "$(dirname "$0")/.."

export HOST_UID="$(id -u)"
export HOST_GID="$(id -g)"
mkdir -p data/exports

if [ "$(uname -s)" = "Darwin" ]; then
    echo "Это macOS. Используйте ./scripts/run-macos.sh (Docker Desktop + XQuartz)" >&2
    echo "или готовое приложение AttendanceTracker.app из архива." >&2
    exit 1
fi

if [ -z "${DISPLAY:-}" ]; then
    echo "Переменная DISPLAY не задана: запустите скрипт из графического сеанса." >&2
    exit 1
fi

# Доступ к X-серверу открывается только для текущего пользователя, а не для всех.
if command -v xhost >/dev/null 2>&1; then
    xhost "+SI:localuser:$(id -un)" >/dev/null
fi

docker compose -f docker-compose.yml -f docker-compose.linux.yml up --build app
