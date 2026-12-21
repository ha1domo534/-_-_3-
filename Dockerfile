# syntax=docker/dockerfile:1

# ---------- Этап 1: сборка и модульные тесты ----------
FROM ubuntu:24.04 AS build

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build \
        qt6-base-dev qt6-declarative-dev libqt6sql6-sqlite libgl-dev \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt ./
COPY src ./src
COPY qml ./qml
COPY tests ./tests
COPY tools ./tools

# Образ не соберётся, если хотя бы один тест не пройдёт.
RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DATTENDANCE_BUILD_TESTS=ON \
 && cmake --build build \
 && QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure \
 && cmake --install build --prefix /opt/attendance

# ---------- Этап 2: минимальный образ для запуска ----------
FROM ubuntu:24.04 AS runtime

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
        libqt6sql6-sqlite qt6-qpa-plugins \
        qml6-module-qtqml qml6-module-qtqml-models qml6-module-qtqml-workerscript \
        qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-layouts \
        qml6-module-qtquick-controls qml6-module-qtquick-templates \
        fonts-dejavu-core libgl1 libegl1 \
 && rm -rf /var/lib/apt/lists/*

COPY --from=build /opt/attendance/bin/attendance /usr/local/bin/attendance

# Программная отрисовка: не нужен доступ к видеокарте из контейнера.
ENV ATTENDANCE_DB_PATH=/data/attendance.db \
    ATTENDANCE_EXPORT_DIR=/data/exports \
    QT_QPA_PLATFORM=xcb \
    QT_QUICK_BACKEND=software \
    QT_X11_NO_MITSHM=1 \
    HOME=/home/app

# Пользователь по умолчанию без прав root; в docker-compose подменяется на UID хоста.
# В образе ubuntu:24.04 UID 1000 занят пользователем ubuntu, его заменяем.
RUN (userdel --remove ubuntu 2>/dev/null || true) \
 && useradd --uid 1000 --create-home --home-dir /home/app app \
 && mkdir -p /data && chown app:app /data
USER 1000:1000

VOLUME ["/data"]
ENTRYPOINT ["/usr/local/bin/attendance"]
