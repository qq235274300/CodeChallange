# 实战框架设计 Challenge

> 目标读者：有 5~10 年 C++ 经验，想从"能写"升级到"会设计"。  
> 训练方向：模块边界、资源所有权、错误传播、可测试性、并发边界。  
> 连贯主题：构建一个**设备帧流管理系统**，每天的模块最终可以组合成一个完整运行的框架。

---

## 如何使用这套题目

每天固定 4 步：

1. **先实现**：写出能跑的版本
2. **回答设计问题**：每道题都有「你必须回答」的问题，先自己写下答案
3. **升级**：按升级要求迭代
4. **写三行总结**：今天最丑的地方 / 最值钱的改进 / 明天还想优化什么

新建 VS 项目时，文件夹命名：`Day01_Result`、`Day02_Resource` 以此类推。

---

---

# Stage 1：地基层（Day 1–3）

> 这三个组件是后续所有模块的基础设施。后面每道题都会用到它们。

---

## Day 1：`result<T, E>` — 错误传播的基础

### 背景

你的设备初始化链路大概是这样的：

```
open_device() → query_capabilities() → allocate_buffer() → configure() → start()
```

每步都可能失败。现在项目里可能是异常、返回 bool、或者输出参数混用。  
这道题的目标是建立一个**统一的错误传播机制**。

### 接口要求

```cpp
// 基本构造
result<int, std::string> ok_val = ok(42);
result<int, std::string> err_val = err("device not found");

// 检查与取值
if (r.is_ok())   { use(r.value()); }
if (r.is_err())  { log(r.error()); }

// 链式调用（最重要）
auto final = open_device(id)
    .and_then([](Device d) { return query_caps(d); })
    .and_then([](Caps c)   { return allocate_buffer(c); })
    .map_error([](RawError e) { return UserError{e.code, e.msg}; });
```

### 约束

- `result` 不允许默认构造（必须明确是 ok 还是 err）
- `value()` 在 is_err() 时行为未定义（不用加运行时检查，这是调用者的责任）
- 不依赖异常

### 你必须回答的设计问题

1. `and_then` 和 `map` 的区别是什么？什么时候用哪个？
2. `map_error` 的作用是什么？在哪一层做错误转换是对的？
3. 如果 `E` 是一个需要携带调用位置（文件名+行号）的类型，怎么设计？

### 升级

```cpp
// 支持 void 成功类型
result<void, Error> do_init();

// 支持 try_get，有默认值
int val = r.value_or(0);

// 支持解包操作符（可选）
auto& v = *r;  // 等价于 r.value()
```

---

## Day 2：资源所有权三层模型

### 背景

设备资源（buffer、context、handle）的生命周期是系统最容易出 bug 的地方。  
这道题的目标是建立一套**表达所有权意图**的工具，让"谁拥有这个资源"从注释变成类型。

### 三个类

```cpp
// 独占所有权，不可拷贝，可移动
unique_res<T, Deleter>

// 共享所有权，引用计数，可拷贝
shared_res<T, Deleter>

// 非拥有引用，可能失效
weak_res<T>
```

### 接口要求

```cpp
// unique_res
auto buf = unique_res<GpuBuffer>(create_buffer(size), destroy_buffer);
buf.reset();           // 立刻释放
auto raw = buf.release(); // 放弃所有权，返回裸资源

// shared_res
auto shared = make_shared_res<Texture>(load_texture(path), free_texture);
auto copy = shared;    // 引用计数 +1

// weak_res
auto weak = shared.downgrade();
if (auto locked = weak.lock()) {
    // locked 是 shared_res，此时资源有效
}
```

### 你必须回答的设计问题

1. `weak_res::lock()` 失败时，返回 `optional<shared_res>` 还是 `result<shared_res, Error>`？区别在哪？
2. `Deleter` 应该存在对象里，还是作为模板参数（零大小优化）？
3. 设备丢失时，如何把所有 `shared_res` 都标记为"已失效"，让 `lock()` 返回失败？

### 升级

```cpp
// 支持自定义 invalid 值检查（不只是 nullptr）
unique_res<HANDLE, CloseHandle, INVALID_HANDLE_VALUE>

// 支持 observer 接口：资源释放前通知
buf.on_release([](GpuBuffer* b) { log("buffer released"); });
```

---

## Day 3：设备状态机（守卫转换）

### 背景

设备有明确的生命周期，错误的状态调用会导致崩溃或未定义行为。  
这道题的目标是：**让非法状态转换在代码层面不可能发生，而不是靠注释或运行时 assert。**

### 状态定义

```
Uninitialized
    ↓ initialize()
Initializing
    ↓ on_ready()             ↓ on_error()
  Ready                     Error
    ↓ start()                 ↓ recover()
  Running  ←→ pause()      Ready
    ↓ stop()
  Stopping
    ↓ on_stopped()
  Stopped
```

### 接口要求

```cpp
DeviceStateMachine sm;

// 合法转换
sm.initialize();   // Uninitialized → Initializing
sm.on_ready();     // Initializing  → Ready
sm.start();        // Ready         → Running
sm.pause();        // Running       → Paused
sm.resume();       // Paused        → Running

// 非法转换必须返回 error，不能崩溃
auto r = sm.start();  // 当前是 Uninitialized
assert(r.is_err());

// 查询
sm.current_state();
sm.can_transition_to(DeviceState::Running);
```

### 你必须回答的设计问题

1. 状态转换的合法性检查，放在调用方还是状态机内部？
2. 非法转换：返回 `result` error、抛异常、还是 `assert`？为什么？
3. 如何支持"进入/退出某个状态时自动触发回调"（entry/exit action）？

### 升级

```cpp
// 支持状态转换的 guard（只有满足条件才允许转换）
sm.add_guard(DeviceState::Running, DeviceState::Paused, [&] {
    return current_frame_count > 0;
});

// 支持转换历史记录（用于诊断）
auto history = sm.transition_history();
```

---

---

# Stage 2：设备层（Day 4–6）

---

## Day 4：设备接口设计（可测试性优先）

### 背景

真实设备是不可测试的——它依赖硬件，有状态，有延迟。  
这道题的目标是：**设计一个设备接口，使业务逻辑与具体设备实现完全解耦，Mock 可以无缝替换真实设备。**

### 接口要求

```cpp
class IDevice {
public:
    virtual ~IDevice() = default;

    virtual result<void, DeviceError>  initialize(const DeviceConfig&) = 0;
    virtual result<void, DeviceError>  shutdown() = 0;
    virtual result<void, DeviceError>  submit_frame(const Frame&) = 0;
    virtual result<DeviceCaps, DeviceError> query_caps() const = 0;
    virtual DeviceState                state() const = 0;
};
```

然后实现两个版本：

- `RealDevice`：桩实现，打印操作日志即可（不需要真硬件）
- `MockDevice`：可以注入行为，用于测试

```cpp
MockDevice mock;
mock.on_initialize([](const DeviceConfig&) -> result<void, DeviceError> {
    return err(DeviceError::NotFound);
});

// 现在所有依赖 IDevice 的代码都可以用 mock 测试
```

### 你必须回答的设计问题

1. `submit_frame` 是同步还是异步的？如果异步，完成通知怎么设计？
2. `DeviceConfig` 应该是值类型、const 引用，还是 `shared_ptr`？为什么？
3. NVI（Non-Virtual Interface）模式和纯虚接口的区别是什么？这里用哪个更好？

### 升级

```cpp
// NVI 模式：公开非虚接口，内部调用私有虚函数
class IDevice {
public:
    result<void, DeviceError> initialize(const DeviceConfig& cfg) {
        if (state() != DeviceState::Uninitialized)
            return err(DeviceError::InvalidState);
        return do_initialize(cfg);  // 留给子类实现
    }
private:
    virtual result<void, DeviceError> do_initialize(const DeviceConfig&) = 0;
};
```

---

## Day 5：线程安全命令队列（含关闭语义）

### 背景

设备操作不能在任意线程调用——它只能在设备线程处理。  
所有其他线程通过命令队列提交请求，设备线程消费并执行。

### 接口要求

```cpp
CommandQueue queue;

// 任意线程：提交命令，立即返回
queue.post(InitCommand{config});
queue.post(FrameCommand{frame});
queue.post(ShutdownCommand{});

// 设备线程：处理命令
queue.run_one();           // 处理一个，阻塞直到有命令
queue.try_run_one();       // 非阻塞，没有命令返回 false
queue.run_until_shutdown(); // 持续处理直到收到 ShutdownCommand

// 关闭
queue.close();  // 不再接受新命令，已有命令继续处理完
```

### 命令定义

```cpp
struct InitCommand    { DeviceConfig config; };
struct FrameCommand   { Frame frame; };
struct ShutdownCommand{};

using Command = std::variant<InitCommand, FrameCommand, ShutdownCommand>;
```

### 你必须回答的设计问题

1. `close()` 之后还有线程在 `post()`，`post()` 应该返回什么？
2. 队列里已有的命令，关闭后是"全部执行完"还是"直接丢弃"？这个策略应该可配置吗？
3. 用 `std::variant<...>` 还是虚函数多态来表示命令类型？各自的权衡是什么？

### 升级

```cpp
// 支持优先级：紧急命令插队
queue.post_urgent(EmergencyStopCommand{});

// 支持命令取消（返回 token，cancel token 后命令不执行）
auto token = queue.post_cancellable(FrameCommand{frame});
token.cancel();

// 支持等待命令完成
auto future = queue.post_with_result(QueryCommand{});
auto caps = future.get();  // 阻塞直到设备线程执行完
```

---

## Day 6：事件总线（生命周期安全）

### 背景

设备状态变化需要通知 UI、日志、监控等多个订阅方。  
但订阅方的生命周期比设备短——设备还活着，UI 可能已经析构。

### 接口要求

```cpp
EventBus bus;

// 订阅：返回 token，token 析构时自动取消订阅
auto token = bus.subscribe<DeviceStateChangedEvent>([this](const DeviceStateChangedEvent& e) {
    update_ui(e.new_state);
});

// 发布
bus.publish(DeviceStateChangedEvent{ .old_state = Ready, .new_state = Running });

// token 析构 → 自动取消，不会再收到回调
```

### 事件定义

```cpp
struct DeviceStateChangedEvent {
    DeviceState old_state;
    DeviceState new_state;
};

struct FrameDroppedEvent {
    uint64_t frame_id;
    std::string reason;
};

struct DeviceErrorEvent {
    DeviceError error;
    std::string context;
};
```

### 你必须回答的设计问题

1. 用 `weak_ptr` 解决悬空回调，还是用订阅 token？两者在并发场景下的区别？
2. `publish()` 是同步调用所有回调，还是异步分发？各自的风险是什么？
3. 如果回调里又调用了 `bus.publish()`，会死锁吗？如何处理？

### 升级

```cpp
// 支持过滤器
auto token = bus.subscribe<DeviceStateChangedEvent>(
    [this](const auto& e) { update_ui(e.new_state); },
    [](const auto& e) { return e.new_state == DeviceState::Error; }  // 只关心 Error 事件
);

// 支持一次性订阅
auto token = bus.subscribe_once<DeviceStateChangedEvent>([](const auto& e) {
    log("first state change: {}", e.new_state);
});
```

---

---

# Stage 3：数据流（Day 7–9）

---

## Day 7：帧内存池（零拷贝传递）

### 背景

帧数据可能是几十 MB，绝对不能拷贝。  
这道题的目标是：**帧在 producer → pipeline → device 之间传递时，始终零拷贝，且所有权清晰。**

### 接口要求

```cpp
FramePool pool(/*capacity=*/8, /*frame_size=*/1920 * 1080 * 4);

// Producer 申请帧
auto frame = pool.acquire();  // 返回 result<PooledFrame, PoolError>
if (!frame) { /* pool 满了 */ }

fill(*frame, pixel_data);

// 移交所有权给 pipeline
pipeline.submit(std::move(*frame));

// PooledFrame 析构时自动归还 pool
// 无需手动 release
```

### 约束

- `PooledFrame` 是 move-only（禁止拷贝，防止意外归还两次）
- 归还操作在析构函数里完成，通过反向引用 pool
- pool 析构时，等待所有 `PooledFrame` 归还（或立即报错）

### 你必须回答的设计问题

1. `PooledFrame` 持有 pool 的引用——如果 pool 先析构了怎么办？
2. pool 满时 `acquire()` 是阻塞等待、返回 error、还是强制扩容？这个策略谁来决定？
3. 如何在 debug 模式下检测"帧已归还但仍被使用"的 use-after-return bug？

### 升级

```cpp
// 支持对齐分配（GPU DMA 要求 256 字节对齐）
FramePool pool(8, frame_size, /*alignment=*/256);

// 支持帧元数据
frame->timestamp = now();
frame->sequence_id = ++frame_counter;

// pool 使用统计
auto stats = pool.stats();
// stats.total / stats.in_use / stats.peak_usage
```

---

## Day 8：处理管线（Stage 组合）

### 背景

帧从 producer 到 device 要经过多个处理阶段：解码 → 缩放 → 色彩转换。  
每个 stage 是独立的、可替换的、可测试的。

### 接口要求

```cpp
// 定义 stage
class IStage {
public:
    virtual result<Frame, PipelineError> process(Frame input) = 0;
    virtual std::string_view name() const = 0;
};

// 组合 pipeline
Pipeline pipeline;
pipeline.add_stage(std::make_unique<DecodeStage>());
pipeline.add_stage(std::make_unique<ScaleStage>(1920, 1080));
pipeline.add_stage(std::make_unique<ColorConvertStage>(ColorSpace::BT709));

// 处理
auto output = pipeline.process(std::move(raw_frame));
```

### 约束

- 某个 stage 失败时，携带 stage 名称的错误信息传出
- stage 之间的数据传递是 move，不是拷贝
- pipeline 本身不拥有数据，只转发

### 你必须回答的设计问题

1. stage 失败时，是立即返回 error，还是跳过这个 stage 继续？由谁决定这个策略？
2. `process()` 是同步的还是可以异步的？如果要支持异步 stage，接口怎么变？
3. 如何在不修改 stage 代码的情况下，给每个 stage 加计时诊断？

### 升级

```cpp
// 支持条件 stage（某些条件下跳过）
pipeline.add_stage(std::make_unique<ScaleStage>(1920, 1080),
    [&](const Frame& f) { return f.width != 1920; }  // 已经是目标分辨率就跳过
);

// 支持 pipeline 的性能统计
auto report = pipeline.last_run_report();
for (auto& stage_stat : report.stages) {
    log("{}: {}ms", stage_stat.name, stage_stat.duration_ms);
}
```

---

## Day 9：重构日

### 任务

从你实际工作的代码中挑一个类，满足以下任意一个条件：

- 超过 200 行
- 同时负责资源管理和业务逻辑
- 错误处理用了三种以上不同的方式（异常、bool、输出参数混用）
- 有明显的"不知道谁拥有这个指针"的地方

### 用前 8 天的工具重构它

- 用 `result<T, E>` 统一错误处理
- 用 `unique_res` / `shared_res` 明确资源所有权
- 把状态管理提取成 `DeviceStateMachine`
- 把跨线程通信改成 `CommandQueue`

### 这一天没有新技术，只有判断力

写下：
- 原来代码最危险的地方是什么
- 重构后接口最大的改变是什么
- 还有哪里不满意但暂时没有更好的方案

---

---

# Stage 4：系统整合（Day 10–12）

---

## Day 10：诊断层（零开销可观测性）

### 背景

系统上线后，性能问题和 bug 必须能在生产环境诊断，但诊断代码不能影响性能。

### 接口要求

```cpp
// 作用域计时
{
    TRACE_SCOPE("submit_frame");
    device.submit_frame(frame);
}  // 自动记录耗时

// 计数器
COUNTER_INC("frames_submitted");
COUNTER_ADD("bytes_transferred", frame.size());

// 结构化日志（不是 printf 风格）
LOG_INFO("device state changed", {
    {"device_id", device_id},
    {"old_state", old_state},
    {"new_state", new_state}
});

// 读取统计
auto stats = Diagnostics::snapshot();
```

### 约束

- Release 构建中，`TRACE_SCOPE` 和 `COUNTER_*` 的开销必须为零（编译期消除）
- backend 可以运行时替换（控制台 / 文件 / 空设备）
- 线程安全

### 你必须回答的设计问题

1. "零开销"怎么实现？用 `#ifdef`、模板、还是 `if constexpr`？
2. 计数器用原子操作还是线程本地存储？各自的权衡？
3. 日志和 tracing 是同一套机制还是分开设计？为什么？

### 升级

```cpp
// 支持采样（高频路径不是每次都记录）
TRACE_SCOPE_SAMPLED("process_pixel", /*every_n=*/100);

// 支持直方图（不只是平均值）
HISTOGRAM_RECORD("frame_latency_ms", latency);

// 支持导出为 JSON / CSV
Diagnostics::export_to_file("diag_report.json");
```

---

## Day 11：设备丢失与恢复

### 背景

3D 设备会断开重连（拔插、驱动崩溃、电源管理）。  
这道题的目标是：**系统能自动检测到设备丢失，执行恢复流程，而上层业务感知到的只是一次短暂中断。**

### 场景

```
正常运行中
  → DeviceErrorEvent 触发（模拟设备丢失）
  → 状态机进入 Error 状态
  → 命令队列停止接受新命令
  → 释放所有设备资源（帧池归还、buffer 释放）
  → 等待 500ms 后尝试重新初始化
  → 成功 → 状态机回到 Ready → 恢复帧流
  → 失败 → 重试 3 次 → 放弃，通知上层
```

### 接口要求

```cpp
class DeviceRecoveryManager {
public:
    DeviceRecoveryManager(IDevice& device, DeviceStateMachine& sm, CommandQueue& queue);

    void on_device_lost();   // 由事件总线触发

    // 配置恢复策略
    void set_max_retries(int n);
    void set_retry_delay(std::chrono::milliseconds delay);
    void on_recovery_failed(std::function<void()> callback);
    void on_recovery_succeeded(std::function<void()> callback);
};
```

### 你必须回答的设计问题

1. 恢复流程是同步执行（阻塞当前线程）还是异步执行（另起线程）？
2. 恢复过程中 producer 还在产生帧，这些帧怎么处理？丢弃还是缓存？
3. 最大重试次数、重试间隔这些策略，应该硬编码在 `DeviceRecoveryManager` 里，还是从外部注入？

### 升级

```cpp
// 支持指数退避重试
manager.set_retry_policy(ExponentialBackoff{
    .initial_delay = 100ms,
    .max_delay = 5s,
    .multiplier = 2.0
});

// 支持健康检查（在重新初始化前先探测设备是否可用）
manager.set_health_check([](IDevice& d) -> bool {
    return d.query_caps().is_ok();
});
```

---

## Day 12：集成测试（Mock 驱动）

### 目标

不依赖任何真实硬件，用 `MockDevice` 跑一个完整的系统场景测试。

### 场景 1：正常启动与关机

```
初始化设备 → 推送 10 帧 → 验证每帧被 submit → 正常关机
验证：
  - 状态机经历了正确的转换序列
  - 帧池所有帧都归还
  - 命令队列干净关闭，无泄漏
```

### 场景 2：设备丢失与恢复

```
正常运行中 → MockDevice 在第 5 帧时返回 DeviceError::Lost
  → 验证恢复流程被触发
  → 第 2 次重试成功
  → 验证帧流从第 6 帧继续
  → 验证 DeviceStateChangedEvent 被正确发布
```

### 场景 3：命令队列压力测试

```
10 个线程同时 post FrameCommand
设备线程消费所有命令
关闭时验证：没有命令丢失，没有死锁，没有崩溃
```

### 这一天告诉你什么

**难以测试的地方，就是设计耦合过重的地方。**  
如果某个场景写起来非常别扭，回去看对应模块的接口，改它。

---

---

# 附录：设计原则备忘

## 判断所有权时问自己

- 这个对象由谁创建？
- 由谁销毁？
- 中间有没有转移过所有权？
- 如果销毁提前发生，谁会崩溃？

## 判断接口设计时问自己

- 这个参数是 in / out / in-out？
- 调用方需要关心实现细节吗？
- 如果我要换一个实现，接口需要改吗？
- Mock 这个接口需要多少工作？

## 判断错误处理时问自己

- 这个错误是调用方的错（bad input）还是系统的错（环境问题）？
- 调用方能处理这个错误吗？还是只能向上传播？
- 错误信息够不够诊断问题？

## 判断并发边界时问自己

- 哪些数据会被多个线程访问？
- 访问点在哪里？
- 加锁的粒度够细吗？
- 有没有可能死锁（锁的顺序是否一致）？

---

*每完成一道题，回来看一遍这个附录，对照检查一遍。*
