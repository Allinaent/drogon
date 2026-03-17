#!/bin/bash

# 生成自签名 SSL 证书脚本
# 用于开发和测试环境

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "Generating self-signed SSL certificates..."

# 生成私钥
openssl genrsa -out server.key 2048

# 生成证书签名请求 (CSR)
openssl req -new -key server.key -out server.csr -subj "/C=CN/ST=Beijing/L=Beijing/O=AuthModule/OU=IT/CN=localhost"

# 生成自签名证书 (有效期 365 天)
openssl x509 -req -days 365 -in server.csr -signkey server.key -out server.crt

# 移除 CSR 文件
rm server.csr

# 设置适当的权限
chmod 600 server.key
chmod 644 server.crt

echo "SSL certificates generated successfully!"
echo "  - server.crt: Certificate file"
echo "  - server.key: Private key file"
echo ""
echo "Note: These are self-signed certificates for development only."
echo "For production, use certificates from a trusted CA."
