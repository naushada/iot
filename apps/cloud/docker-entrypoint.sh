#!/bin/sh
# Cloud image entrypoint.
#
# For the HTTPS iot-httpd, self-provision a self-signed TLS cert using the
# image's own openssl if one isn't already present at the configured path.
# This makes HTTPS fully self-contained: no host openssl, no run.sh cert
# step, no mounted cert — just a writable volume at the cert's directory.
# It also drops root for ds-server and iot-httpd (see the end). Every other
# service (iot-cloudd, lwm2m-*) passes straight through untouched.
#
# Host the cert should be valid for: TLS_HOST env (run.sh passes the host's
# public IP). For a self-signed cert the SAN is cosmetic anyway (browsers
# warn regardless), but we set it correctly when we know it.
set -e

is_httpd=0
is_ds=0
firmware=""
persist=""
socket=""
scheme=""
cert=""
key=""
for a in "$@"; do
  case "$a" in
    iot-httpd)     is_httpd=1 ;;
    ds-server)     is_ds=1 ;;
    firmware-dir=*) firmware="${a#firmware-dir=}" ;;
    --persist-dir=*) persist="${a#--persist-dir=}" ;;
    --socket=*)    socket="${a#--socket=}" ;;
    http-scheme=*) scheme="${a#http-scheme=}" ;;
    http-cert=*)   cert="${a#http-cert=}" ;;
    http-key=*)    key="${a#http-key=}" ;;
  esac
done

if [ "$is_httpd" = "1" ] && [ "$scheme" = "https" ] && [ -n "$cert" ] && [ -n "$key" ] \
   && { [ ! -s "$cert" ] || [ ! -s "$key" ]; }; then
  host="${TLS_HOST:-$(hostname -i 2>/dev/null | awk '{print $1}')}"
  host="${host:-localhost}"
  case "$host" in
    *[!0-9.]*) san="DNS:$host" ;;   # has a non-digit/dot → treat as hostname
    *)         san="IP:$host" ;;
  esac
  mkdir -p "$(dirname "$cert")" "$(dirname "$key")"
  echo "iot-entrypoint: generating self-signed TLS cert (CN=$host, SAN=$san) -> $cert"
  openssl req -x509 -newkey rsa:2048 -nodes -days 825 \
    -keyout "$key" -out "$cert" -subj "/CN=$host" -addext "subjectAltName=$san"
fi

# Neither needs root. Volumes made by an earlier image belong to root, so hand
# them over first. The names must be the command's first word: `is_*` above also
# matches an argument, and only the service itself may be switched.
if [ "$(id -u)" = "0" ]; then
  if [ "$1" = "ds-server" ] && [ "$is_ds" = "1" ]; then
    for d in "$persist" "${socket%/*}"; do
      [ -n "$d" ] && mkdir -p "$d" && chown -R cloud-svc:cloud-svc "$d"
    done
    exec setpriv --reuid=cloud-svc --regid=cloud-svc --init-groups "$@"
  fi
  if [ "$1" = "iot-httpd" ] && [ "$is_httpd" = "1" ]; then
    # The firmware feed, the telemetry spool (iot-cloudd and the ingest job
    # also write there, as root) and the TLS certificate.
    for d in "$firmware" /var/lib/iot/telemetry-spool \
             "${cert:+${cert%/*}}" "${key:+${key%/*}}"; do
      if [ -n "$d" ] && [ -d "$d" ]; then
        # A read-only mount is left as it is.
        chown -R cloud-web:cloud-web "$d" || echo "iot-entrypoint: cannot own $d"
      fi
    done
    # cloud-web, not cloud-svc: the data store's rules check the primary group,
    # so this user connects (supplementary group) without the device keys.
    # net_bind_service: the default HTTP port is 80.
    exec setpriv --reuid=cloud-web --regid=cloud-web --init-groups \
      --inh-caps=+net_bind_service --ambient-caps=+net_bind_service "$@"
  fi
fi

exec "$@"
