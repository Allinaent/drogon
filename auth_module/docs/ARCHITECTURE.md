# 用户认证模块架构文档

## 1. 项目概述

本项目是基于 Drogon C++20 Web 框架开发的用户认证模块，提供 JWT（JSON Web Token）登录验证功能。

### 1.1 主要功能

- **用户注册**：支持用户名、密码、邮箱注册
- **用户登录**：验证用户凭据并返回 JWT Token
- **JWT 验证**：中间件自动验证请求 Token
- **HTTPS 支持**：配置 SSL/TLS 加密通信

### 1.2 技术栈

- **框架**：Drogon (C++20)
- **数据库**：SQLite3/PostgreSQL/MySQL
- **加密**：OpenSSL (bcrypt, HMAC-SHA256)
- **JSON**：JsonCpp
- **构建工具**：CMake

---

## 2. 系统架构

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                              客户端 (Client)                                 │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐                       │
│  │  Web Browser │  │  Mobile App  │  │  Test Client │                       │
│  └──────┬───────┘  └──────┬───────┘  └──────┬───────┘                       │
└─────────┼─────────────────┼─────────────────┼───────────────────────────────┘
          │                 │                 │
          └─────────────────┴─────────────────┘
                            │ HTTPS/HTTP
┌───────────────────────────┼─────────────────────────────────────────────────┐
│                           ▼                                                 │
│  ┌──────────────────────────────────────────────────────────────────────┐   │
│  │                         Drogon HTTP Server                           │   │
│  │  ┌────────────────────────────────────────────────────────────────┐  │   │
│  │  │                     中间件层 (Middleware)                       │  │   │
│  │  │  ┌──────────────────────────────────────────────────────────┐  │  │   │
│  │  │  │              JwtMiddleware (JWT 验证)                     │  │  │   │
│  │  │  │  • 提取 Token from Authorization Header                  │  │  │   │
│  │  │  │  • 验证 Token 签名和过期时间                              │  │  │   │
│  │  │  │  • 注入用户信息到请求属性                                  │  │  │   │
│  │  │  └──────────────────────────────────────────────────────────┘  │  │   │
│  │  └────────────────────────────────────────────────────────────────┘  │   │
│  │                              │                                        │   │
│  │                              ▼                                        │   │
│  │  ┌────────────────────────────────────────────────────────────────┐  │   │
│  │  │                    控制器层 (Controllers)                       │  │   │
│  │  │  ┌──────────────────────────────────────────────────────────┐  │  │   │
│  │  │  │              AuthController (认证控制器)                  │  │  │   │
│  │  │  │  • POST /api/auth/register    用户注册                   │  │  │   │
│  │  │  │  • POST /api/auth/login       用户登录                   │  │  │   │
│  │  │  │  • GET  /api/auth/me          获取当前用户               │  │  │   │
│  │  │  └──────────────────────────────────────────────────────────┘  │  │   │
│  │  └────────────────────────────────────────────────────────────────┘  │   │
│  │                              │                                        │   │
│  │                              ▼                                        │   │
│  │  ┌────────────────────────────────────────────────────────────────┐  │   │
│  │  │                     服务层 (Services)                           │  │   │
│  │  │  ┌──────────────────┐  ┌──────────────────┐                   │  │   │
│  │  │  │   JwtUtil        │  │  BcryptUtil      │                   │  │   │
│  │  │  │   (JWT 工具)      │  │  (密码加密)       │                   │  │   │
│  │  │  └──────────────────┘  └──────────────────┘                   │  │   │
│  │  └────────────────────────────────────────────────────────────────┘  │   │
│  │                              │                                        │   │
│  │                              ▼                                        │   │
│  │  ┌────────────────────────────────────────────────────────────────┐  │   │
│  │  │                     数据层 (Data Layer)                         │  │   │
│  │  │  ┌──────────────────┐  ┌──────────────────┐                   │  │   │
│  │  │  │   UserRepository │  │      User        │                   │  │   │
│  │  │  │   (数据访问)      │  │    (领域模型)     │                   │  │   │
│  │  │  └──────────────────┘  └──────────────────┘                   │  │   │
│  │  └────────────────────────────────────────────────────────────────┘  │   │
│  │                              │                                        │   │
│  │                              ▼                                        │   │
│  │  ┌────────────────────────────────────────────────────────────────┐  │   │
│  │  │                      数据库 (Database)                          │  │   │
│  │  │              SQLite3 / PostgreSQL / MySQL                      │  │   │
│  │  └────────────────────────────────────────────────────────────────┘  │   │
│  └──────────────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 3. 模块详细说明

### 3.1 中间件层 (Middleware)

#### JwtMiddleware

- **功能**：验证 JWT Token 的有效性
- **位置**：`src/middleware/JwtMiddleware.cc`
- **工作流程**：
  1. 检查请求路径是否需要跳过验证
  2. 从 Authorization Header 提取 Token
  3. 验证 Token 签名和过期时间
  4. 将用户信息注入请求属性

### 3.2 控制器层 (Controllers)

#### AuthController

- **功能**：处理用户认证相关请求
- **位置**：`src/controllers/AuthController.cc`
- **接口**：

| 方法 | 路径 | 描述 | 认证 |
|------|------|------|------|
| POST | /api/auth/register | 用户注册 | 否 |
| POST | /api/auth/login | 用户登录 | 否 |
| GET | /api/auth/me | 获取当前用户 | 是 |

### 3.3 工具类 (Utils)

#### JwtUtil

- **功能**：JWT Token 的生成和验证
- **算法**：HS256 (HMAC-SHA256)
- **Token 有效期**：24 小时

#### BcryptUtil

- **功能**：密码哈希加密和验证
- **算法**：bcrypt
- **工作因子**：默认 12

#### ResponseUtil

- **功能**：统一 JSON 响应格式
- **状态码**：符合 RESTful 规范

### 3.4 数据层 (Data Layer)

#### User 模型

```cpp
class User {
    int _id;                    // 用户ID
    string _username;           // 用户名
    string _password;           // 密码哈希
    string _email;              // 邮箱
    time_point _createdAt;      // 创建时间
    time_point _updatedAt;      // 更新时间
};
```

#### UserRepository

- **功能**：用户数据的增删改查
- **方法**：findById, findByUsername, create, update, remove

---

## 4. 请求流程

### 4.1 用户注册流程

```
┌─────────┐     POST /api/auth/register      ┌─────────────┐
│ Client  │ ─────────────────────────────────>│   Server    │
│         │  {username, password, email}      │             │
│         │                                   │  1. 验证参数 │
│         │                                   │  2. 检查重复 │
│         │                                   │  3. 密码加密 │
│         │                                   │  4. 保存用户 │
│         │     200 OK {user}                 │             │
│         │ <─────────────────────────────────│             │
└─────────┘                                   └─────────────┘
```

### 4.2 用户登录流程

```
┌─────────┐     POST /api/auth/login         ┌─────────────┐
│ Client  │ ─────────────────────────────────>│   Server    │
│         │  {username, password}             │             │
│         │                                   │  1. 查找用户 │
│         │                                   │  2. 验证密码 │
│         │                                   │  3. 生成JWT  │
│         │     200 OK {token, user}          │             │
│         │ <─────────────────────────────────│             │
└─────────┘                                   └─────────────┘
```

### 4.3 受保护资源访问流程

```
┌─────────┐     GET /api/auth/me             ┌─────────────┐     ┌─────────────┐
│ Client  │ ─────────────────────────────────>│ JwtMiddleware│────>│AuthController│
│         │  Authorization: Bearer <token>    │             │     │             │
│         │                                   │  1. 提取Token│     │  1. 获取用户ID│
│         │                                   │  2. 验证签名 │     │  2. 查询用户  │
│         │                                   │  3. 检查过期 │     │  3. 返回信息  │
│         │                                   │  4. 注入属性 │     │             │
│         │     200 OK {user}                 │             │     │             │
│         │ <─────────────────────────────────│ <───────────│ <───│             │
└─────────┘                                   └─────────────┘     └─────────────┘
```

---

## 5. 安全设计

### 5.1 密码安全

- 使用 bcrypt 算法进行密码哈希
- 自动处理盐值，防止彩虹表攻击
- 工作因子可调（默认 12）

### 5.2 JWT 安全

- 使用 HS256 算法签名
- Token 包含过期时间（24小时）
- 支持 Token 黑名单（可扩展）

### 5.3 传输安全

- 支持 HTTPS/TLS 加密
- 可配置最低 TLS 版本
- 支持 HTTP/2

### 5.4 防护机制

- SQL 注入防护（参数化查询）
- XSS 防护（JSON 转义）
- CSRF 防护（Token 验证）

---

## 6. 配置说明

### 6.1 数据库配置

```json
{
    "db_clients": [{
        "rdbms": "sqlite3",      // 可选: postgresql, mysql, sqlite3
        "filename": "auth.db",   // SQLite3 数据库文件
        "host": "127.0.0.1",     // 数据库主机
        "port": 5432,            // 数据库端口
        "dbname": "auth_db",     // 数据库名
        "user": "dbuser",        // 用户名
        "passwd": "dbpass"       // 密码
    }]
}
```

### 6.2 JWT 配置

```json
{
    "custom_config": {
        "jwt_secret": "your-secret-key",
        "token_expiry": 86400     // Token 有效期（秒）
    }
}
```

### 6.3 SSL 配置

```json
{
    "ssl": {
        "cert": "certs/server.crt",
        "key": "certs/server.key"
    },
    "listeners": [{
        "port": 8443,
        "https": true
    }]
}
```

---

## 7. API 文档

### 7.1 注册接口

**请求**
```http
POST /api/auth/register
Content-Type: application/json

{
    "username": "john_doe",
    "password": "secure_password",
    "email": "john@example.com"
}
```

**成功响应**
```http
HTTP/1.1 200 OK
Content-Type: application/json

{
    "code": 0,
    "message": "User registered successfully",
    "data": {
        "id": 1,
        "username": "john_doe",
        "email": "john@example.com",
        "createdAt": "2024-01-01T00:00:00Z",
        "updatedAt": "2024-01-01T00:00:00Z"
    }
}
```

### 7.2 登录接口

**请求**
```http
POST /api/auth/login
Content-Type: application/json

{
    "username": "john_doe",
    "password": "secure_password"
}
```

**成功响应**
```http
HTTP/1.1 200 OK
Content-Type: application/json

{
    "code": 0,
    "message": "Login successful",
    "data": {
        "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
        "tokenType": "Bearer",
        "expiresIn": 86400,
        "user": {
            "id": 1,
            "username": "john_doe",
            "email": "john@example.com"
        }
    }
}
```

### 7.3 获取当前用户

**请求**
```http
GET /api/auth/me
Authorization: Bearer <token>
```

**成功响应**
```http
HTTP/1.1 200 OK
Content-Type: application/json

{
    "code": 0,
    "message": "success",
    "data": {
        "id": 1,
        "username": "john_doe",
        "email": "john@example.com"
    }
}
```

### 7.4 错误响应

```http
HTTP/1.1 401 Unauthorized
Content-Type: application/json

{
    "code": 2001,
    "message": "Invalid token",
    "data": null
}
```

---

## 8. 部署指南

### 8.1 编译

```bash
cd auth_module
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### 8.2 生成证书

```bash
cd certs
./generate_certs.sh
```

### 8.3 运行

```bash
./auth_module config.json
```

### 8.4 测试

```bash
# 注册用户
./auth_client register testuser testpass test@example.com

# 登录
./auth_client login testuser testpass

# 获取用户信息
./auth_client me

# 运行完整测试
./auth_client test
```

---

## 9. 目录结构

```
auth_module/
├── CMakeLists.txt              # CMake 构建配置
├── config.json                 # 应用配置文件
├── include/                    # 头文件目录
│   ├── controllers/
│   │   └── AuthController.h
│   ├── middleware/
│   │   └── JwtMiddleware.h
│   ├── models/
│   │   ├── User.h
│   │   └── UserRepository.h
│   └── utils/
│       ├── JwtUtil.h
│       ├── BcryptUtil.h
│       └── ResponseUtil.h
├── src/                        # 源文件目录
│   ├── main.cc                 # 程序入口
│   ├── controllers/
│   │   └── AuthController.cc
│   ├── middleware/
│   │   └── JwtMiddleware.cc
│   ├── models/
│   │   ├── User.cc
│   │   └── UserRepository.cc
│   ├── utils/
│   │   ├── JwtUtil.cc
│   │   ├── BcryptUtil.cc
│   │   └── ResponseUtil.cc
│   └── client/
│       └── AuthClient.cc       # 测试客户端
├── certs/                      # SSL 证书目录
│   └── generate_certs.sh
├── docs/                       # 文档目录
│   └── architecture.md
└── build/                      # 构建输出目录
```

---

## 10. 扩展建议

### 10.1 功能扩展

- [ ] 刷新 Token 机制
- [ ] 用户角色和权限管理
- [ ] 邮箱验证
- [ ] 密码重置
- [ ] 多因素认证 (MFA)
- [ ] OAuth2/SSO 集成

### 10.2 性能优化

- [ ] Redis 缓存
- [ ] 数据库连接池
- [ ] Token 黑名单缓存
- [ ] 限流和防暴力破解

### 10.3 监控和日志

- [ ] Prometheus 指标
- [ ] 结构化日志
- [ ] 分布式追踪
