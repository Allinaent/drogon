# 用户认证模块 (Auth Module)

基于 Drogon C++20 Web 框架的 JWT 用户认证模块。

## 功能特性

- ✅ JWT Token 认证
- ✅ bcrypt 密码加密
- ✅ HTTPS/TLS 支持
- ✅ RESTful API 设计
- ✅ 跨域支持 (CORS)
- ✅ SQLite3/PostgreSQL/MySQL 支持
- ✅ 统一响应格式
- ✅ 完整的测试客户端

## 快速开始

### 环境要求

- C++20 兼容编译器 (GCC 10+, Clang 12+, MSVC 2019+)
- CMake 3.16+
- Drogon 框架
- OpenSSL
- JsonCpp

### 安装依赖

```bash
# macOS
brew install drogon openssl jsoncpp cmake

# Ubuntu/Debian
sudo apt-get install libdrogon-dev libssl-dev libjsoncpp-dev cmake

# CentOS/RHEL
sudo yum install drogon-devel openssl-devel jsoncpp-devel cmake3
```

### 编译项目

```bash
cd auth_module
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### 生成 SSL 证书

```bash
cd ../certs
chmod +x generate_certs.sh
./generate_certs.sh
```

### 运行服务

```bash
cd build
./auth_module ../config.json
```

服务将在以下地址启动：
- HTTP: http://localhost:8080
- HTTPS: https://localhost:8443

## API 接口

### 用户注册

```bash
curl -X POST http://localhost:8080/api/auth/register \
  -H "Content-Type: application/json" \
  -d '{
    "username": "john_doe",
    "password": "secure_password",
    "email": "john@example.com"
  }'
```

### 用户登录

```bash
curl -X POST http://localhost:8080/api/auth/login \
  -H "Content-Type: application/json" \
  -d '{
    "username": "john_doe",
    "password": "secure_password"
  }'
```

### 获取当前用户

```bash
curl -X GET http://localhost:8080/api/auth/me \
  -H "Authorization: Bearer <your_token>"
```

## 使用测试客户端

```bash
# 注册用户
./auth_client register testuser testpass123 test@example.com

# 登录
./auth_client login testuser testpass123

# 获取用户信息（需要 token）
./auth_client me --token <your_token>

# 运行完整测试
./auth_client test
```

## 配置说明

编辑 `config.json` 文件：

### 数据库配置

```json
{
    "db_clients": [{
        "rdbms": "sqlite3",
        "filename": "auth.db"
    }]
}
```

### JWT 密钥

```json
{
    "custom_config": {
        "jwt_secret": "your-super-secret-key"
    }
}
```

### SSL 证书

```json
{
    "ssl": {
        "cert": "certs/server.crt",
        "key": "certs/server.key"
    }
}
```

## 项目结构

```
auth_module/
├── CMakeLists.txt          # 构建配置
├── config.json             # 应用配置
├── include/                # 头文件
│   ├── controllers/
│   ├── middleware/
│   ├── models/
│   └── utils/
├── src/                    # 源文件
│   ├── main.cc
│   ├── controllers/
│   ├── middleware/
│   ├── models/
│   ├── utils/
│   └── client/
├── certs/                  # SSL 证书
└── docs/                   # 文档
```

## 架构设计

详见 [docs/architecture.md](docs/architecture.md)

## 安全说明

- 生产环境请修改默认 JWT 密钥
- 使用强密码策略
- 定期更换 SSL 证书
- 启用 HTTPS 强制跳转
- 配置适当的 CORS 策略

## 许可证

MIT License
