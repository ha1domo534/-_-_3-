#!/usr/bin/env bash
# Запуск контейнера на macOS через Docker Desktop и XQuartz.
# Требуется: Docker Desktop, XQuartz с включённым параметром
# «Settings → Security → Allow connections from network clients» (после включения перезапустить XQuartz).
set -euo pipefail

cd "$(dirname "$0")/.."

if ! command -v docker >/dev/null 2>&1; then
    echo "Docker не найден. Установите Docker Desktop: https://www.docker.com/products/docker-desktop/" >&2
    exit 1
fi

XHOST=/opt/X11/bin/xhost
if [ ! -x "$XHOST" ]; then
    echo "XQuartz не найден. Установите его: https://www.xquartz.org/ и войдите в систему заново." >&2
    exit 1
fi

open -a XQuartz
sleep 2

# Контейнер подключается к XQuartz по TCP (порт 6000). Если XQuartz запущен
# с параметром -nolisten tcp, настройка не включена или XQuartz не перезапущен.
if pgrep -fl "Xquartz" | grep -q -- "-nolisten tcp"; then
    echo "XQuartz не принимает подключения от контейнера." >&2
    echo "Включите XQuartz → Settings → Security → «Allow connections from network clients»," >&2
    echo "затем закройте XQuartz (Cmd+Q) и запустите скрипт снова." >&2
    exit 1
fi
# Подключение к X-серверу разрешается только с локального адреса, через который ходит Docker Desktop.
DISPLAY=:0 "$XHOST" +localhost >/dev/null

export HOST_UID="$(id -u)"
export HOST_GID="$(id -g)"
mkdir -p data/exports

docker compose -f docker-compose.yml -f docker-compose.macos.yml up --build app
