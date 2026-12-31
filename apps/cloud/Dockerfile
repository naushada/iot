# ============================================================
# Stage 1: Build C++ modules
# ============================================================
FROM docker.io/library/ubuntu:22.04 AS builder
ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get -o Acquire::Check-Date=false update && \
    apt-get install -y --no-install-recommends \
    build-essential cmake ninja-build pkg-config autoconf \
    libssl-dev zlib1g-dev libreadline-dev libsqlite3-dev \
    liblua5.3-dev lua5.3 wget ca-certificates \
    && rm -rf /var/lib/apt/lists/*
# libsqlite3-dev: the lwm2m binary links DurableSampleBuffer (always compiled
# in; the cloud just never enables it via iot.telemetry.db.path).

# ACE/TAO 7.0.0 (~60s)
RUN wget -q https://github.com/DOCGroup/ACE_TAO/releases/download/ACE%2BTAO-7_0_0/ACE+TAO-7.0.0.tar.gz \
    -O /tmp/ace.tar.gz && cd /tmp && tar xzf ace.tar.gz && cd ACE_wrappers && \
    echo '#include "ace/config-linux.h"' > ace/config.h && \
    echo 'include $(ACE_ROOT)/include/makeinclude/platform_linux.GNU' > include/makeinclude/platform_macros.GNU && \
    export ACE_ROOT=/tmp/ACE_wrappers && make -j$(nproc) -C ace && \
    mkdir -p /usr/local/ACE_TAO-7.0.0/include /usr/local/ACE_TAO-7.0.0/lib && \
    cp -r ace/ /usr/local/ACE_TAO-7.0.0/include/ && \
    cp ace/libACE.so.* /usr/local/ACE_TAO-7.0.0/lib/ && \
    ln -sf libACE.so.7.0.0 /usr/local/ACE_TAO-7.0.0/lib/libACE.so && \
    ldconfig && echo /usr/local/ACE_TAO-7.0.0/lib > /etc/ld.so.conf.d/ace.conf && \
    rm -rf /tmp/ACE_wrappers /tmp/ace.tar.gz

# ── VPN PKI: per-build CA + server cert (xpmile pattern) ─────
# CA key is generated and used to sign server + client certs,
# then PURGED so it never lands in the final image.  iot-cloudd
# generates per-device client certs at provision time by reading
# ca.key from a mounted secret volume at runtime.
RUN mkdir -p /etc/iot/vpn /etc/iot/vpn/ca && cd /tmp && \
    openssl genrsa -out ca.key 4096 && \
    openssl req -new -x509 -days 3650 -key ca.key -out ca.crt \
        -subj "/O=IoT Cloud/CN=iot-cloud-ca" && \
    openssl genrsa -out server.key 2048 && \
    openssl req -new -key server.key -out server.csr \
        -subj "/O=IoT Cloud/CN=cloud-vpn" && \
    openssl x509 -req -days 3650 -in server.csr \
        -CA ca.crt -CAkey ca.key -CAcreateserial -out server.crt && \
    cp ca.crt /etc/iot/vpn/ca/ca.crt && \
    cp server.crt server.key /etc/iot/vpn/ && \
    rm -f server.csr ca.srl && \
    echo "VPN PKI generated — CA valid 10 years, server valid 10 years"

COPY VERSION /src/VERSION
COPY modules/ /src/modules/
COPY apps/ /src/apps/
COPY apps/cloud/server/ /src/apps/cloud/server/

# Build data-store (needs ACE + Lua)
RUN mkdir -p /tmp/bds && cd /tmp/bds && \
    cmake /src/modules/data-store \
    -DCMAKE_BUILD_TYPE=Release \
    -DACE_ROOT=/usr/local/ACE_TAO-7.0.0 \
    -DLUA_INCLUDE_DIR=/usr/include/lua5.3 \
    -GNinja && ninja -j$(nproc)

# Build http-server (needs data-store client + ACE + OpenSSL)
RUN mkdir -p /tmp/bhttp && cd /tmp/bhttp && \
    cmake /src/modules/http-server \
    -DCMAKE_BUILD_TYPE=Release \
    -DACE_ROOT=/usr/local/ACE_TAO-7.0.0 \
    -DLUA_INCLUDE_DIR=/usr/include/lua5.3 \
    -DBUILD_HTTP_SERVER_TESTS=OFF \
    -GNinja && ninja -j$(nproc)

# Build cloud server daemon (iot-cloudd) — links against ds lib
RUN mkdir -p /tmp/bcloud && cd /tmp/bcloud && \
    cmake /src/apps/cloud/server \
    -DCMAKE_BUILD_TYPE=Release \
    -DACE_ROOT=/usr/local/ACE_TAO-7.0.0 \
    -DDATASTORE_LIB=/tmp/bds/libdatastore_client.a \
    && make -j2

# Build iot-relayd, the remote device-UI relay (esp32/docs/21).
RUN mkdir -p /tmp/brelay && cd /tmp/brelay && \
    cmake /src/modules/server/relay \
    -DCMAKE_BUILD_TYPE=Release \
    -DACE_ROOT=/usr/local/ACE_TAO-7.0.0 \
    -DLUA_INCLUDE_DIR=/usr/include/lua5.3 \
    -DBUILD_RELAY_DAEMON=ON \
    -GNinja && ninja -j$(nproc) iot-relayd

# Build vendored tinydtls — produces libtinydtls.a, which the lwm2m
# target links. autoconf → autoheader → configure → make libtinydtls.a.
# The repo .gitignore excludes apps/3rdparty/tinydtls/doc/, so its
# autoconf inputs (doc/Makefile.in, doc/Doxyfile.in) aren't in the build
# context; stub them so configure completes (we don't build the docs).
RUN cd /src/apps/3rdparty/tinydtls && \
    mkdir -p doc && \
    [ -f doc/Makefile.in ] || : > doc/Makefile.in && \
    [ -f doc/Doxyfile.in ] || : > doc/Doxyfile.in && \
    autoconf && autoheader && ./configure && \
    rm -f libtinydtls.a *.o aes/*.o ecc/*.o sha2/*.o && \
    make libtinydtls.a -j$(nproc)

# Build LwM2M binary (reused in server role for BS + DM).
# IOT_ENABLE_MONGO=OFF is now cleanly supported by apps/CMakeLists.txt
# (the else branch clears BSONCXX_LINK_LIB and MONGOCXX_LINK_LIB).
RUN mkdir -p /tmp/blwm2m && cd /tmp/blwm2m && \
    cmake /src/apps \
    -DCMAKE_BUILD_TYPE=Release \
    -DACE_ROOT=/usr/local/ACE_TAO-7.0.0 \
    -DLUA_INCLUDE_DIR=/usr/include/lua5.3 \
    -DIOT_ENABLE_MONGO=OFF \
    -GNinja && ninja -j$(nproc)

# ============================================================
# Stage 2: Build Angular cloud UI (xpmile pattern)
# ============================================================
FROM docker.io/library/node:18-alpine AS ui-builder
ENV NG_BUILD_MAX_WORKERS=1
ENV NODE_OPTIONS=--max_old_space_size=1024

WORKDIR /ui
COPY apps/cloud/ui/package.json apps/cloud/ui/package-lock.json ./
RUN npm ci 2>/dev/null || npm install --no-audit --no-fund

COPY apps/cloud/ui/ ./
RUN npx ng build --configuration production --base-href /webui/ --progress=false

# ============================================================
# Stage 3: Minimal runtime (xpmile pattern)
# ============================================================
FROM docker.io/library/ubuntu:22.04 AS runtime

RUN apt-get -o Acquire::Check-Date=false update && \
    apt-get install -y --no-install-recommends \
    libssl3 openssl zlib1g libreadline8 liblua5.3-0 libsqlite3-0 iptables nftables openvpn ca-certificates curl \
    && rm -rf /var/lib/apt/lists/*

# PSK provisioning (task P): shared cloud service account/group. The cloud
# server processes (iot-cloudd, lwm2m-bs, lwm2m-dm) run with primary group
# `cloud-svc` so the data-store read_acl/write_acl (gid:cloud-svc) on
# cloud.endpoint.credentials matches them via SO_PEERCRED, while ds-cli run
# as root is denied. ds-server chgrp's its socket to `cloud-svc`
# (ds-socket-group= in docker-compose) so the group can also connect.
# See apps/docs/tdd-psk-provisioning.md (task P) for the docker-compose
# `user:`/capability wiring needed to actually run the containers as this
# account.
RUN groupadd --system cloud-svc && \
    useradd --system --no-create-home --shell /usr/sbin/nologin \
            --gid cloud-svc cloud-svc && \
    groupadd --system cloud-web && \
    useradd --system --no-create-home --shell /usr/sbin/nologin \
            --gid cloud-web --groups cloud-svc cloud-web

# ACE shared libraries
COPY --from=builder /usr/local/ACE_TAO-7.0.0/lib/libACE.so* /usr/local/lib/
# ldconfig under qemu-user (multi-arch arm64 emulation in CI) intermittently
# segfaults (signal 11). Retry a few times so a flaky emulated run doesn't fail
# the build; on real hardware the first call succeeds.
RUN ldconfig || ldconfig || ldconfig

# Binaries
COPY --from=builder /tmp/bds/ds-server /usr/local/bin/
COPY --from=builder /tmp/bds/ds-cli /usr/local/bin/
COPY --from=builder /tmp/bcloud/iot-cloudd /usr/local/bin/
COPY --from=builder /tmp/bhttp/iot-httpd /usr/local/bin/
COPY --from=builder /tmp/brelay/iot-relayd /usr/local/bin/
COPY --from=builder /tmp/blwm2m/lwm2m /usr/local/bin/
# bs-master-wrap: zero-touch HKDF master KMS-wrap operator tool (apps/docs/
# tdd-bs-hkdf-zerotouch.md). Copied straight from the build dir — it is not
# install()ed (would fail the Yocto device do_package QA), so the cloud picks it
# up here.
COPY --from=builder /tmp/blwm2m/bs-master-wrap /usr/local/bin/

# Static assets — both cloud UI (webui/) and device UI (webui/) served
# by iot-httpd depending on www-dir.
COPY --from=ui-builder /ui/dist/cloud-ui /usr/share/iot/cloud-www/webui/

# VPN server PKI (ca.crt + server.crt/key) generated in the builder stage.
# Without this the runtime image has no /etc/iot/vpn and openvpn(8) fails
# to start (--ca/--cert/--key: No such file or directory).
COPY --from=builder /etc/iot/vpn /etc/iot/vpn

# Schemas (device + cloud — same ds-server loads both)
COPY modules/data-store/schemas/iot.lua /etc/iot/ds-schemas/
COPY modules/data-store/schemas/services.lua /etc/iot/ds-schemas/
COPY modules/http-server/schemas/http.lua /etc/iot/ds-schemas/
COPY modules/http-server/schemas/auth.lua /etc/iot/ds-schemas/
COPY modules/server/lwm2m/schemas/cloud.lua /etc/iot/ds-schemas/
COPY modules/net/router/schemas/net.lua /etc/iot/ds-schemas/
COPY modules/openvpn/client/schemas/vpn.lua /etc/iot/ds-schemas/
COPY modules/wan/wifi/client/schemas/wifi.lua /etc/iot/ds-schemas/

# Device configs (LwM2M objects — reused by lwm2m binary in server role)
COPY apps/config/ /etc/iot/config/

RUN mkdir -p /var/run/iot /var/lib/iot

# Entrypoint: self-provisions a self-signed TLS cert for the https iot-httpd
# (using the image's own openssl) when none exists, then exec's the service.
# Every other service passes straight through. Makes HTTPS self-contained —
# no host openssl, no run.sh cert step.
COPY apps/cloud/docker-entrypoint.sh /usr/local/bin/docker-entrypoint.sh
RUN chmod +x /usr/local/bin/docker-entrypoint.sh
ENTRYPOINT ["/usr/local/bin/docker-entrypoint.sh"]

# CoAP/DTLS (5683 DM, 5684 BS) are UDP — make it explicit (EXPOSE defaults to
# TCP). 8080 HTTP API and 1194 OpenVPN are TCP.
EXPOSE 8080 5683/udp 5684/udp 1194

# Default: start ds-server then iot-httpd (single-container mode).
# docker-compose overrides CMD per service.
CMD ds-server --socket=/var/run/iot/data_store.sock \
    --schema-dir=/etc/iot/ds-schemas \
    --persist-dir=/var/lib/iot & \
    sleep 2 && \
    exec iot-httpd ds-socket=/var/run/iot/data_store.sock \
        http-port=8080 www-dir=/usr/share/iot/cloud-www
