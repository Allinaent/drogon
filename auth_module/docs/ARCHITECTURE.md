# Drogon 用户认证模块架构文档

## 1. 项目概述

本项目基于 C++20 和 Drogon 框架实现了一个完整的用户认证模块，提供 JWT 登录验证功能。支持 HTTPS 安全连接，包含服务端和客户端实现。

## 2. 系统架构图

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                              客户端层 (Client Layer)                          │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  ┌──────────────────┐    ┌──────────────────┐    ┌──────────────────┐     │
│  │   Web Browser    │    │   Mobile App     │    │   CLI Client     │     │
│  └────────┬─────────┘    └────────┬─────────┘    └────────┬─────────┘     │
│           │                       │                       │                 │
│           └───────────────────────┼───────────────────────┘                 │
│                                   │ HTTPS                                   │
│                                   ▼                                         │
└─────────────────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────────────────┐
│                              服务端层 (Server Layer)                          │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                        Drogon HTTP Server                            │   │
│  │  ┌─────────────────────────────────────────────────────────────┐   │   │
│  │  │                    HTTPS Listener (8443)                     │   │   │
│  │  │                    HTTP Listener (8080)                       │   │   │
│  │  └─────────────────────────────────────────────────────────────┘   │   │
│  │                                │                                     │   │
│  │                                ▼                                     │   │
│  │  ┌─────────────────────────────────────────────────────────────┐   │   │
│  │  │                    JWT Middleware                             │   │   │
│  │  │  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐         │   │   │
│  │  │  │   Token     │  │   Token     │  │   Inject    │         │   │   │
│  │  │  │  Extract    │─▶│   Verify    │─▶│  User Info  │         │   │   │
│  │  │  └─────────────┘  └─────────────┘  └─────────────┘         │   │   │
│  │  └─────────────────────────────────────────────────────────────┘   │   │
│  │                                │                                     │   │
│  │                                ▼                                     │   │
│  │  ┌─────────────────────────────────────────────────────────────┐   │   │
│  │  │                   Auth Controller                             │   │   │
│  │  │  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐         │   │   │
│  │  │  │  Register   │  │    Login    │  │  Get Info   │         │   │   │
│  │  │  │   /register │  │   /login    │  │   /user     │         │   │   │
│  │  │  └─────────────┘  └─────────────┘  └─────────────┘         │   │   │
│  │  └─────────────────────────────────────────────────────────────┘   │   │
│  │                                │                                     │   │
│  │                                ▼                                     │   │
│  │  ┌─────────────────────────────────────────────────────────────┐   │   │
│  │  │                    Utility Layer                              │   │   │
│  │  │  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐         │   │   │
│  │  │  │  JwtUtils   │  │PasswordUtils│  │ ApiResponse │         │   │   │
│  │  │  │             │  │  (PBKDF2)   │  │             │         │   │   │
│  │  │  └─────────────┘  └─────────────┘  └─────────────┘         │   │   │
│  │  └─────────────────────────────────────────────────────────────┘   │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                   │                                         │
│                                   ▼                                         │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                      Database Layer (PostgreSQL)                     │   │
│  │  ┌─────────────────────────────────────────────────────────────┐   │   │
│  │  │                        users table                            │   │   │
│  │  │  ┌─────────┬──────────┬──────────┬─────────┬───────────┐   │   │   │
│  │  │  │   id    │ username │ password │  email  │ timestamps│   │   │   │
│  │  │  │ SERIAL  │ VARCHAR  │ VARCHAR  │ VARCHAR │   BIGINT  │   │   │   │
│  │  │  └─────────┴──────────┴──────────┴─────────┴───────────┘   │   │   │
│  │  └─────────────────────────────────────────────────────────────┘   │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

## 3. 组件详细说明

### 3.1 目录结构

```
auth_module/
├── config.json              # 服务配置文件
├── CMakeLists.txt           # 构建配置
├── include/                 # 头文件目录
│   ├── JwtUtils.h           # JWT 工具类
│   ├── PasswordUtils.h      # 密码加密工具
│   └── ApiResponse.h        # API 响应封装
├── src/                     # 源代码目录
│   ├── main.cc              # 主程序入口
│   ├── controllers/         # 控制器目录
│   │   ├── AuthController.h
│   │   └── AuthController.cc
│   ├── middleware/          # 中间件目录
│   │   ├── JwtMiddleware.h
│   │   └── JwtMiddleware.cc
│   ├── utils/               # 工具类目录
│   │   ├── JwtUtils.cc
│   │   ├── PasswordUtils.cc
│   │   └── ApiResponse.cc
│   └── client/              # 客户端目录
│       ├── AuthClient.h
│       └── AuthClient.cc
├── scripts/                 # 脚本目录
│   ├── init_db.sql          # 数据库初始化
│   └── generate_certs.sh    # 证书生成脚本
├── certs/                   # SSL 证书目录
│   ├── server.crt
│   └── server.key
└── docs/                    # 文档目录
    └── ARCHITECTURE.md
```

### 3.2 核心组件

#### 3.2.1 AuthController (认证控制器)

负责处理用户认证相关的 HTTP 请求：

| 接口 | 方法 | 路径 | 描述 |
|------|------|------|------|
| userRegister | POST | /api/auth/register | 用户注册 |
| userLogin | POST | /api/auth/login | 用户登录 |
| getUserInfo | GET | /api/auth/user | 获取用户信息 |

#### 3.2.2 JwtMiddleware (JWT 中间件)

请求拦截流程：

```
请求进入
    │
    ▼
┌─────────────────┐
│ 检查请求路径    │
└────────┬────────┘
         │
    ┌────┴────┐
    │是认证路径?│
    └────┬────┘
         │
    ┌────┴────┐
    │         │
   Yes       No
    │         │
    ▼         ▼
 放行请求  ┌─────────────────┐
          │ 提取 Token      │
          └────────┬────────┘
                   │
              ┌────┴────┐
              │Token存在?│
              └────┬────┘
                   │
              ┌────┴────┐
              │         │
             No        Yes
              │         │
              ▼         ▼
          返回401   ┌─────────────────┐
                    │ 验证 Token      │
                    └────────┬────────┘
                             │
                        ┌────┴────┐
                        │验证成功? │
                        └────┬────┘
                             │
                        ┌────┴────┐
                        │         │
                       No        Yes
                        │         │
                        ▼         ▼
                    返回401   注入用户信息
                              放行请求
```

#### 3.2.3 JwtUtils (JWT 工具类)

JWT Token 结构：

```
┌─────────────────────────────────────────────────────────────────┐
│                         JWT Token                                │
├─────────────────┬─────────────────────┬─────────────────────────┤
│     Header      │       Payload       │       Signature         │
│   (Base64URL)   │    (Base64URL)      │      (Base64URL)        │
├─────────────────┼─────────────────────┼─────────────────────────┤
│ {               │ {                   │ HMACSHA256(             │
│   "alg":"HS256",│   "sub": userId,    │   base64(header) + "."  │
│   "typ":"JWT"   │   "username": ...,  │   + base64(payload),    │
│ }               │   "email": ...,     │   secret                │
│                 │   "iat": issuedAt,  │ )                       │
│                 │   "exp": expiresAt, │                         │
│                 │   "iss": issuer     │                         │
│                 │ }                   │                         │
└─────────────────┴─────────────────────┴─────────────────────────┘
```

#### 3.2.4 PasswordUtils (密码工具类)

使用 PBKDF2-HMAC-SHA256 算法进行密码加密：

```
明文密码 + 随机盐值
        │
        ▼
┌─────────────────────┐
│ PBKDF2-HMAC-SHA256  │
│ (work_factor=12)    │
└─────────────────────┘
        │
        ▼
    哈希密码
格式: $pbkdf2$12$<salt>$<hash>
```

### 3.3 数据流图

#### 3.3.1 用户注册流程

```
┌────────┐     ┌────────────┐     ┌────────────┐     ┌──────────┐
│ Client │     │ Controller │     │  Utils     │     │ Database │
└───┬────┘     └─────┬──────┘     └─────┬──────┘     └────┬─────┘
    │                │                   │                 │
    │ POST /register │                   │                 │
    │ {username,     │                   │                 │
    │  password,     │                   │                 │
    │  email}        │                   │                 │
    │───────────────▶│                   │                 │
    │                │                   │                 │
    │                │ validateInput()   │                 │
    │                │──────────────────▶│                 │
    │                │                   │                 │
    │                │ checkExists()     │                 │
    │                │──────────────────────────────────▶│
    │                │                   │                 │
    │                │◀──────────────────────────────────│
    │                │                   │                 │
    │                │ hashPassword()    │                 │
    │                │──────────────────▶│                 │
    │                │                   │                 │
    │                │◀──────────────────│                 │
    │                │                   │                 │
    │                │ INSERT user       │                 │
    │                │──────────────────────────────────▶│
    │                │                   │                 │
    │                │◀──────────────────────────────────│
    │                │                   │                 │
    │◀───────────────│                   │                 │
    │ {id, username, │                   │                 │
    │  email}        │                   │                 │
    │                │                   │                 │
```

#### 3.3.2 用户登录流程

```
┌────────┐     ┌────────────┐     ┌────────────┐     ┌──────────┐
│ Client │     │ Controller │     │  Utils     │     │ Database │
└───┬────┘     └─────┬──────┘     └─────┬──────┘     └────┬─────┘
    │                │                   │                 │
    │ POST /login    │                   │                 │
    │ {username,     │                   │                 │
    │  password}     │                   │                 │
    │───────────────▶│                   │                 │
    │                │                   │                 │
    │                │ SELECT user       │                 │
    │                │──────────────────────────────────▶│
    │                │                   │                 │
    │                │◀──────────────────────────────────│
    │                │                   │                 │
    │                │ verifyPassword()  │                 │
    │                │──────────────────▶│                 │
    │                │                   │                 │
    │                │◀──────────────────│                 │
    │                │                   │                 │
    │                │ generateToken()   │                 │
    │                │──────────────────▶│                 │
    │                │                   │                 │
    │                │◀──────────────────│                 │
    │                │                   │                 │
    │◀───────────────│                   │                 │
    │ {token,        │                   │                 │
    │  expires_in,   │                   │                 │
    │  user}         │                   │                 │
    │                │                   │                 │
```

## 4. API 接口文档

### 4.1 用户注册

**请求**
```
POST /api/auth/register
Content-Type: application/json

{
    "username": "testuser",
    "password": "password123",
    "email": "test@example.com"
}
```

**成功响应**
```
HTTP/1.1 201 Created
Content-Type: application/json

{
    "code": 0,
    "message": "User registered successfully",
    "data": {
        "id": 1,
        "username": "testuser",
        "email": "test@example.com",
        "created_at": 1700000000
    }
}
```

**错误响应**
```
HTTP/1.1 400 Bad Request
Content-Type: application/json

{
    "code": 400,
    "message": "Username is required"
}
```

### 4.2 用户登录

**请求**
```
POST /api/auth/login
Content-Type: application/json

{
    "username": "testuser",
    "password": "password123"
}
```

**成功响应**
```
HTTP/1.1 200 OK
Content-Type: application/json

{
    "code": 0,
    "message": "Login successful",
    "data": {
        "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
        "expires_in": 86400,
        "user": {
            "id": 1,
            "username": "testuser",
            "email": "test@example.com"
        }
    }
}
```

### 4.3 获取用户信息

**请求**
```
GET /api/auth/user
Authorization: Bearer <token>
```

**成功响应**
```
HTTP/1.1 200 OK
Content-Type: application/json

{
    "code": 0,
    "message": "Success",
    "data": {
        "id": 1,
        "username": "testuser",
        "email": "test@example.com",
        "created_at": 1700000000
    }
}
```

## 5. 安全配置

### 5.1 HTTPS 证书

生成自签名证书：

```bash
chmod +x scripts/generate_certs.sh
./scripts/generate_certs.sh
```

### 5.2 JWT 密钥配置

在 `config.json` 的 `custom_config` 中配置：

```json
{
    "custom_config": {
        "jwt_secret": "your-super-secret-key-min-256-bits",
        "jwt_issuer": "drogon-auth",
        "token_expiration": 86400
    }
}
```

## 6. 构建与运行

### 6.1 构建项目

```bash
cd auth_module
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### 6.2 初始化数据库

```bash
psql -U postgres -c "CREATE DATABASE auth_db;"
psql -U postgres -d auth_db -f scripts/init_db.sql
```

### 6.3 运行服务

```bash
./bin/auth_server
```

## 7. 命名规范

| 类型 | 规范 | 示例 |
|------|------|------|
| 类名 | PascalCase | `AuthController` |
| 方法名 | camelCase | `userLogin` |
| 成员变量 | 下划线前缀 | `_dbClient` |
| 常量 | 全大写下划线 | `TOKEN_EXPIRATION_SECONDS` |
| 文件名 | *Controller.{h,cc} | `AuthController.h` |

## 8. 错误码定义

| HTTP 状态码 | 错误码 | 描述 |
|-------------|--------|------|
| 200 | 0 | 成功 |
| 201 | 0 | 创建成功 |
| 400 | 400 | 请求参数错误 |
| 401 | 401 | 未授权/Token 无效 |
| 404 | 404 | 资源不存在 |
| 409 | 409 | 资源冲突 |
| 500 | 500 | 服务器内部错误 |
