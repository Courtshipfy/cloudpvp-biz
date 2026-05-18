# cloudpvp 后端迁移到 C++ 路线图

## 1. 目标与原则

### 1.1 最终目标
- 将当前基于 Spring Boot / Spring Cloud 的后端服务逐步迁移为 C++ 服务体系。
- 保持现有业务能力可用：认证、网关、大厅、玩家状态、玩法配置、用户摘要。
- 在迁移过程中保证可回滚、可观测、可灰度发布。

### 1.2 核心原则
- **先兼容，后替换**：优先实现协议兼容，再逐步替换模块。
- **双轨运行**：Java 旧服务与 C++ 新服务并行一段时间。
- **接口优先**：优先冻结并标准化 HTTP/WebSocket/内部 RPC 协议。
- **最小化一次性重写风险**：按域拆分，分阶段迁移。

---

## 2. 现状模块映射（Java -> C++）

| 现有模块 | 现职责 | C++ 目标服务 |
| --- | --- | --- |
| `cloudpvp-gateway` | 路由、过滤、CORS | `cpp-gateway` |
| `cloudpvp-auth` | Steam OpenID、回调、发 token | `cpp-auth` |
| `cloudpvp-lobby` | 大厅创建/加入/离开、主机切换、WS 推送 | `cpp-lobby` |
| `cloudpvp-play` | 游戏/模式配置查询 | `cpp-play` |
| `cloudpvp-state` | 玩家在线状态与状态 WS | `cpp-state` |
| `cloudpvp-user-summary` | 用户资料聚合 | `cpp-user-summary` |
| `cloudpvp-core` | 共享模型/常量/异常 | `cpp-core`（纯 C++ 公共库） |
| `cloudpvp-beans` | Spring 配置/组件 | 分散到各 C++ 服务启动与配置层 |

---

## 3. 推荐 C++ 技术栈

## 3.1 服务框架（建议二选一）
1. **Drogon**（HTTP + WebSocket 一体，开发效率高）
2. **Boost.Beast + Asio**（灵活性高，但工程复杂度更高）

建议：第一阶段选 **Drogon** 快速落地，降低重写成本。

## 3.2 数据与中间件
- Redis：`redis-plus-plus`（底层 hiredis）
- JSON：`nlohmann/json` 或 `simdjson`（性能优先）
- HTTP 客户端：`cpr` 或框架内置客户端
- JWT：`jwt-cpp`

## 3.3 构建与依赖管理
- 构建：`CMake`
- 包管理：`vcpkg`（建议）或 Conan
- 测试：`GoogleTest`
- 代码质量：`clang-format`、`clang-tidy`

## 3.4 可观测性
- 日志：`spdlog`
- 指标：Prometheus exporter
- 链路追踪：OpenTelemetry C++（按需）

---

## 4. 目标仓库结构（建议）

```text
cloudpvp-biz/
├── cpp/
│   ├── cpp-core/
│   ├── cpp-gateway/
│   ├── cpp-auth/
│   ├── cpp-lobby/
│   ├── cpp-play/
│   ├── cpp-state/
│   ├── cpp-user-summary/
│   ├── cmake/
│   └── CMakeLists.txt
└── (保留原 Java 模块用于对照与双轨运行)
```

---

## 5. 分阶段迁移计划

## Phase 0：准备阶段（1~2 周）

### 目标
- 完成协议梳理、基线建立、CI/CD 骨架。

### 任务
1. 冻结当前 API 契约（HTTP、WS 消息格式、错误码、鉴权头）。
2. 导出现有接口文档（OpenAPI/手工文档都可）。
3. 建立 C++ 工程骨架（`cpp/` 目录 + CMake + vcpkg）。
4. 建立基础组件：日志、配置、错误码、统一响应模型。
5. 新增基线测试：记录关键接口的输入/输出样例。

### 里程碑
- C++ 空服务可启动并通过健康检查。
- CI 可完成构建、单测、格式检查。

---

## Phase 1：共享核心迁移（1~2 周）

### 目标
- 将“与框架无关”的公共模型先迁移。

### 任务
1. 把 `cloudpvp-core` 中共享 DTO/常量/错误码映射到 `cpp-core`。
2. 统一序列化规范（字段名、时间格式、空值策略）。
3. 建立跨语言兼容测试（Java 输出 vs C++ 输出）。

### 里程碑
- `cpp-core` 被多个 C++ 服务可复用。
- 核心模型与错误码兼容率达成预期（建议 >95%）。

---

## Phase 2：低风险服务先迁移（2~4 周）

### 优先顺序
1. `cloudpvp-play` -> `cpp-play`（读多写少，低风险）
2. `cloudpvp-user-summary` -> `cpp-user-summary`（聚合型，可控）

### 任务
1. 一比一复刻接口。
2. 接入现有存储与配置。
3. 通过网关灰度导流 5% -> 20% -> 50% -> 100%。

### 里程碑
- 这两个服务在生产稳定运行。
- Java 版本进入只读维护状态。

---

## Phase 3：认证与状态服务迁移（3~5 周）

### 模块
- `cloudpvp-auth` -> `cpp-auth`
- `cloudpvp-state` -> `cpp-state`

### 关键点
1. 认证流程一致性（Steam OpenID 回调、token 签发与刷新）。
2. 状态服务连接管理（WebSocket 生命周期、心跳、断线重连）。
3. 幂等与时序保证（重复回调、重复上线事件）。

### 里程碑
- 登录成功率、token 校验成功率与 Java 基线一致。
- 在线状态延迟与正确率达标。

---

## Phase 4：大厅与网关迁移（4~6 周）

### 模块
- `cloudpvp-lobby` -> `cpp-lobby`
- `cloudpvp-gateway` -> `cpp-gateway`

### 关键点
1. WebSocket 广播与房间状态一致性。
2. 路由转发、限流、CORS、统一错误处理。
3. 连接洪峰与压测（大厅场景是核心高并发路径）。

### 里程碑
- 大厅关键链路稳定：创建/加入/离开/主机切换。
- 网关灰度切流完成，Java 网关退役。

---

## Phase 5：收尾与退役（1~2 周）

### 任务
1. 下线 Java 服务实例，保留只读归档。
2. 清理旧部署脚本与无用配置。
3. 补齐运维文档、故障手册、容量规划。
4. 进行一次全链路回归测试。

### 里程碑
- C++ 后端全量接管生产流量。

---

## 6. 风险清单与应对

1. **协议不一致**
   - 应对：契约测试 + 回放测试 + 灰度。
2. **WebSocket 行为差异**
   - 应对：连接状态机文档化 + 压测 + 混沌测试。
3. **性能回退**
   - 应对：在 Phase 2 就接入基准测试，持续对比 p95/p99。
4. **团队 C++ 工程化经验不足**
   - 应对：统一模板仓库 + 代码规范 + clang-tidy 门禁。
5. **一次性大重写导致失控**
   - 应对：严格阶段化迁移，每阶段都可回滚。

---

## 7. 验收标准（每阶段通用）

- 功能正确：核心用例全部通过。
- 协议兼容：请求/响应字段、状态码、错误码一致。
- 稳定性：错误率不高于 Java 基线。
- 性能：延迟与吞吐达到或优于基线。
- 可运维：日志、指标、告警完整。

---

## 8. 建议的下一步（你现在可以做）

1. 在分支 `feature/cpp-backend-migration` 下创建 `cpp/` 目录和顶层 `CMakeLists.txt`。
2. 我先帮你落地 `cpp-core` 与 `cpp-play` 两个最小可运行样例。
3. 同时输出一份“Java 接口到 C++ handler 的映射清单”，方便逐个替换。

如果你同意，我下一步就直接在仓库里创建 C++ 工程骨架。