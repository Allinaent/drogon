#!/bin/bash

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CERTS_DIR="${SCRIPT_DIR}/../certs"

mkdir -p "$CERTS_DIR"

echo "Generating SSL certificates..."

openssl genrsa -out "$CERTS_DIR/server.key" 2048

openssl req -new -key "$CERTS_DIR/server.key" -out "$CERTS_DIR/server.csr" -subj "/C=CN/ST=Beijing/L=Beijing/O=DrogonAuth/OU=IT/CN=localhost"

openssl x509 -req -days 365 -in "$CERTS_DIR/server.csr" -signkey "$CERTS_DIR/server.key" -out "$CERTS_DIR/server.crt"

rm -f "$CERTS_DIR/server.csr"

echo "Certificates generated successfully:"
echo "  - $CERTS_DIR/server.key"
echo "  - $CERTS_DIR/server.crt"
