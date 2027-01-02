# The cloud's DTLS server against the ESP32's DTLS client. Context is the repo
# root:  podman build -f apps/test/dtls/Dockerfile .
FROM docker.io/library/ubuntu:22.04
RUN apt-get -o Acquire::Check-Date=false update && \
    apt-get -o Acquire::Check-Date=false install -y --no-install-recommends \
      build-essential autoconf libmbedtls-dev libgtest-dev
WORKDIR /src
COPY apps/3rdparty/tinydtls tinydtls
COPY apps/test/dtls test
# As apps/cloud/Dockerfile builds it.
RUN cd tinydtls && mkdir -p doc && \
    [ -f doc/Makefile.in ] || : > doc/Makefile.in && \
    [ -f doc/Doxyfile.in ] || : > doc/Doxyfile.in && \
    autoconf && autoheader && ./configure && \
    rm -f libtinydtls.a *.o aes/*.o ecc/*.o sha2/*.o && \
    make libtinydtls.a -j"$(nproc)"
RUN g++ -std=c++17 -DDTLSv12 -DWITH_SHA256 -DDTLS_CHECK_CONTENTTYPE -Itinydtls \
      test/final_flight_test.cc tinydtls/libtinydtls.a \
      -lgtest_main -lgtest -lmbedtls -lmbedx509 -lmbedcrypto -pthread \
      -o /tmp/final_flight && /tmp/final_flight
