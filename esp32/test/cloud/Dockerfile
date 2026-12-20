# The cloud servers only, for e2e.sh: the compile stage of apps/cloud/Dockerfile
# (no web UI), with the files laid out as its runtime stage does.
ARG BUILDER=localhost/iot-cloud-builder:m1
FROM ${BUILDER}
RUN groupadd --system cloud-svc && \
    useradd --system --no-create-home --gid cloud-svc cloud-svc && \
    cp /tmp/bds/ds-server /tmp/bds/ds-cli /tmp/blwm2m/lwm2m /usr/local/bin/ && \
    mkdir -p /etc/iot/ds-schemas /etc/iot/config /var/run/iot /var/lib/iot && \
    cp /src/modules/data-store/schemas/iot.lua \
       /src/modules/data-store/schemas/services.lua \
       /src/modules/http-server/schemas/http.lua \
       /src/modules/http-server/schemas/auth.lua \
       /src/modules/server/lwm2m/schemas/cloud.lua \
       /src/modules/net/router/schemas/net.lua \
       /src/modules/openvpn/client/schemas/vpn.lua \
       /src/modules/wan/wifi/client/schemas/wifi.lua /etc/iot/ds-schemas/ && \
    cp -r /src/apps/config/. /etc/iot/config/ && ldconfig
