# N x N Mesh 互连与端点事务建模培训项目

## 1. 项目目标

实现一个简化但功能正确的 `N x N` 二维 Mesh 互连网络模拟器，并在此基础上建模端点之间的请求、响应、处理和写回事务。第三阶段中的 GPU-HBM 只作为一个事务来源示例；在本培训项目内部，它抽象为 mesh 节点之间从单向 `src -> dst` packet 通信扩展成 `read_request -> read_response -> store_request` 三段往返通信。重点是把 cycle-by-cycle 的模型、路由、buffer、链路延迟、端点处理流水、统计和配置跑通；不追求工业级 NoC、GPU 或 HBM 微结构细节。

验收不按开发过程划分，而按功能阶段划分：

| 阶段 | 目标 | 验收重点 |
| --- | --- | --- |
| 第一阶段 | 无故障 `8 x 8` Mesh 正确传包 | XY routing、buffer、link latency、traffic pattern、统计结果正确 |
| 第二阶段 | TOML 配置坏点并绕行 | 坏点源/目的包无效，经过坏点的路径必须绕行，不能死锁 |
| 第三阶段 | 端点 read/response/store 事务 | `src -> dst` 单向通信扩展为请求、响应、写回三段通信，统计 transaction latency 和吞吐 |
| 第四阶段 | 自主探索扩展 | 其他拓扑、路由算法、traffic、事务模型或分析方法 |

## 2. 第一阶段验收标准：8 x 8 无故障 Mesh

第一阶段固定以 `8 x 8` 网络作为验收规模。实现可以支持任意 `N x N`，但验收测试以 `N = 8` 为准。

必须实现：

- 单 flit packet。
- Cycle-by-cycle 推进，采用 `Work()/Xfer()` 或等价的两阶段 next-state 语义。
- 每个 router 有 `east/west/north/south` 4 个方向 input port 和 4 个方向 output port。
- 每个 router 还有一个 `local` 端点接口，local 可能向网络发 packet，也可能从网络收 packet；local 不算 mesh 方向端口。
- 每个方向 input/output port 都用 `SimQueue` 实现，等价为两深 buffer。
- 每个 router 每 cycle 最多选择 1 个可用输入来源处理，包括 4 个方向 input port 或 local injection。
- 被选中的 packet 根据 routing 结果转发到某个方向 output port，或在目的节点交付给 local receive。
- 转发前必须判断目标 output port 是否可写；output port 被占用时，该输入本 cycle 不能弹出，packet 留在原输入端口。
- Link latency 可配置，且满足 `cycle t` 进入 link，最早 `cycle t + latency` 到达。
- XY routing。
- One-to-one、one-to-all、all-to-all traffic。
- Packet 级统计：路径、hop、latency、状态。
- 全局 summary、node stats、link stats。
- `max_cycles` 到达仍未完成的 packet 标记为 timeout。

第一阶段暂不要求：

- Virtual channel。
- Credit-based flow control。
- Wormhole / multi-flit。
- 自适应路由的严格 deadlock-free 证明。
- GUI。

## 3. 第一阶段测试矩阵

第一阶段测试按端到端 workload 验收，不列 one-hop 这类微测例。除特别说明外，网络规模均为 `8 x 8`，routing 为 `xy`，无坏点。

| ID | 测试名 | 配置要点 | 测什么 | 通过标准 |
| --- | --- | --- | --- | --- |
| T01 | one_to_all_each_node | 依次选择 64 个节点作为 source；每个 source 向其他 63 个节点各发 1 个 packet | 所有节点作为源和目的都被覆盖；XY path、hop、latency、node/link 统计都被覆盖 | 每轮 delivered=63；64 轮总 delivered=4032；failed=0；timeout=0 |
| T02 | all_to_all_one_shot | 64 个节点同时向其他 63 个节点各发 1 个 packet | 全网并发、输入选择、output backpressure、热点链路统计 | created=4032；delivered=4032；failed=0；timeout=0；统计中能看到输入选择冲突、output stall 和拥塞 |
| T03 | repeated_all_to_all | 重复执行 all-to-all，例如 repeat=10 | 长时间运行下队列状态、统计累加、packet id/path 记录是否稳定 | created=40320；全部 delivered；无 packet 丢失或重复完成 |
| T04 | random_uniform_low | `duration=10000`，`injection_rate=0.01`，固定 `random_seed`；每 cycle 每个节点独立决定是否发包，目的节点从其他 63 个节点中随机选择 | 随机 traffic 生成、可复现性、低负载 latency 分布 | 相同 seed 下 packet 总数、src/dst 序列和统计结果一致；期望 packet 数约 `64*10000*0.01=6400`；成功率 100%；P50/P90/P99 latency 可输出 |
| T05 | random_uniform_high | `duration=10000`，`injection_rate=0.20`，固定 `random_seed`；目的节点从其他 63 个节点中随机选择 | 高负载下背压、仲裁、公平性和吞吐 | 相同 seed 结果一致；期望 packet 数约 `64*10000*0.20=128000`；不丢包；未完成包只允许在 `max_cycles` 结束时 timeout；统计能解释瓶颈 |
| T06 | repeated_hotspot | 多个 source 重复发往同一个热点 destination | 热点节点附近 buffer、link utilization、arbitration_lost 是否合理 | 热点相关统计显著升高；packet 最终 delivered 或按 max_cycles timeout |
| T07 | config_validation | 非法 size、非法 latency、越界坐标、非法 traffic/routing | 配置校验 | 构建或启动时报清晰错误，不能 silent fallback |

第一阶段通过条件：T01-T07 全部通过。验收重点不是每个小路径，而是端到端 workload 下 packet 总数、成功率、latency、hop、queue、arbitration、node/link stats 都能自洽。

Uniform random 定义：在指定 `duration` 内，每个 cycle、每个节点独立做一次 Bernoulli 试验；命中概率为 `injection_rate`。命中后生成 1 个 packet，`src` 为当前节点，`dst` 从除 `src` 以外的 63 个节点中按 `random_seed` 随机选择。总 packet 数由 `duration * 64 * injection_rate` 决定，实际值允许有随机波动，但同一个 seed 必须完全可复现。

## 4. Router 每拍处理语义

### 4.1 Topology 和端口连接

二维 Mesh 中每个节点最多连接东、西、南、北四个邻居。相邻节点之间的连接是双向的，但双向链路分别由两个方向的 output/input 队列建模。

```text
                         North neighbor (x, y-1)
                       in_south   out_south
                           ^         |
                           |         v
                       out_north  in_north
                +-----------------------------+
West neighbor   |                             |   East neighbor
(x-1, y)        |        Router (x, y)         |   (x+1, y)
out_east -----> | in_west             out_east | -----> in_west
in_east  <----- | out_west            in_east  | <----- out_west
                |                             |
                | local_send      local_recv  |
                +-----------------------------+
                       in_south   out_south
                           ^         |
                           |         v
                       out_north  in_north
                         South neighbor (x, y+1)
```

连接关系：

- 当前节点 `out_east` 连接东邻居 `in_west`。
- 当前节点 `out_west` 连接西邻居 `in_east`。
- 当前节点 `out_north` 连接北邻居 `in_south`。
- 当前节点 `out_south` 连接南邻居 `in_north`。
- `local_send` 表示本节点作为 source 注入 packet。
- `local_recv` 表示 packet 到达目的节点后交付给本节点端点逻辑。

边界节点缺少对应方向的邻居，因此不能向网格外方向发包；routing 产生越界输出必须视为实现错误或配置错误。

### 4.2 每拍输入选择和转发

每个 router 每 cycle 可能同时面对以下输入来源：

- 来自 East 邻居的 packet。
- 来自 West 邻居的 packet。
- 来自 North 邻居的 packet。
- 来自 South 邻居的 packet。
- 自己作为 source 的 local packet queue 中准备注入的 packet。

Router 每 cycle 最多处理其中 1 个输入来源。4 个方向 input port 是真实端口；local injection 是端点到 router 的注入请求，不是 mesh 方向端口。实现必须定义一个公平的输入选择策略，例如 round-robin，在 `east/west/north/south/local_send` 之间选择一个可处理来源。

推荐处理顺序：

1. Link 到达的 packet 尝试写入对应方向 input FIFO。
2. 本地 source queue 若到达 injection cycle，形成一个 local injection 候选；每个 router 每 cycle 最多接受 1 个 local injection。
3. 在 4 个方向 input port 的 head packet 和 local injection 候选之间，按公平策略最多选择 1 个输入来源。
4. 对被选中的 packet 计算下一跳 output port；如果当前节点就是目的节点，则转入 `local_recv`。
5. 如果目标是方向 output port，必须先判断该 output port 对应 `SimQueue` 是否可写。
6. 目标 output port 可写时，packet 写入 output port，并从原输入来源弹出或从 local source queue 消费。
7. 目标 output port 不可写时，本 cycle 不弹出原输入，记录 output stall，packet 留在原处等待后续 cycle。

优先级要求：

- 不允许固定让 local injection 永远优先于 transit packet，否则容易造成转发饥饿。
- 推荐使用 router 级 round-robin 输入选择，选择集合包含 `east/west/north/south/local_send`。
- 如果使用 fixed priority，必须在 README 中说明，并证明验收测试不会出现 starvation。
- Local delivery 进入 `local_recv`；该接口也应有明确吞吐规则，例如每 cycle 可接收 1 个或无限接收，必须写清楚。

### 4.3 Port buffer 和堵塞语义

每个方向 input port 和 output port 都使用 `SimQueue` 实现，等价为两深 buffer。这里的“两深”来自当前 `SimQueue` 的读侧和写侧分离：一个 cycle 写入的 entry 会先进入写侧队列，在后续 `Work()/Xfer()` 推进后变成可读 entry。

端口可写判断必须考虑读侧和写侧总占用，不能只看当前可读 entry。期望行为如下：

```text
cycle t:     output port 写入 packet A。
cycle t+1:   如果下游没有堵塞，packet A 被读走；同一拍仍可写入 packet B。
cycle t+2:   如果 packet B 也正常被读走，端口继续可写。

cycle t:     output port 写入 packet A。
cycle t+1:   下游堵塞，packet A 没有被读走；由于两深 buffer，本拍仍可写入 packet B。
cycle t+2:   下游仍堵塞，A/B 都占住端口 buffer；本拍 output port 不可写，router 必须 stall。
```

因此 output port 是否被占用不是简单的“上一拍写过就不能写”，而是取决于 `SimQueue` 的总占用是否达到两深容量。发生堵塞时，上游 router 不能 silent drop packet，只能保留输入并记录 stall/backpressure 统计。

## 5. 周期推进语义

采用两阶段推进：

```cpp
void Work(); // 只读当前状态，计算 next-state
void Xfer(); // 提交 next-state
```

要求：

- 一个 packet 在同一个 cycle 内不能连续穿过多个 router。
- Link、Router、TrafficGenerator、Stats 的状态更新必须遵守两阶段语义。
- 每个 cycle 后 `cycles++`。
- 如果没有注册任何可推进模块，SimSys 可以直接退出，不应空跑到 `max_cycles`。

Link latency 定义：

```text
latency = L, L >= 1
cycle t: packet 进入 link
cycle t + L: packet 最早到达下一 router
```

## 6. Packet 状态和统计

Packet 状态至少包含：

```text
created
injected
in_buffer
in_link
delivered
failed
timeout
ttl_expired
```

Packet 至少记录：

```cpp
struct Packet {
    int id;
    int src;
    int dst;
    int create_cycle;
    int inject_cycle;
    int receive_cycle;
    int hop_count;
    int ttl;
    PacketStatus status;
    std::vector<int> path;
};
```

Latency 定义必须在 README 中固定。推荐：

```text
latency = receive_cycle - create_cycle
network_latency = receive_cycle - inject_cycle
injection_wait = inject_cycle - create_cycle
```

## 7. 第二阶段验收标准：坏点和绕行

第二阶段通过 TOML 配置坏点，在第一阶段 T01-T07 的端到端 workload 基础上引入 failed node 配置，验证坏点源/目的处理、绕行、不可达、背压和 timeout 行为。第二阶段不再单独设置 one-hop 或单包绕行这类简单微测例。链路故障可作为扩展项。

节点坏点规则：

- 坏点不能作为 source 注入 packet。
- 坏点不能作为 destination 接收 packet。
- 坏点不能作为中间 router 转发 packet。
- `src` 是坏点的 packet 标记为 `failed/source_failed`，不进入网络。
- `dst` 是坏点的 packet 标记为 `failed/destination_failed`，不进入网络或在创建时失败。
- 如果正常 packet 的 XY 路径会经过坏点，routing 必须绕行。

绕行要求：

- 可以在 injection 时为每个 packet 计算一条避开坏点的完整简单路径，也可以每 hop 动态计算下一跳。
- 如果动态计算，必须有 TTL，且不能在验收测试中出现死锁或 livelock。
- 如果无可达路径，packet 标记为 `failed/unreachable`。
- 第二阶段验收关注功能正确和不会卡死，不要求形式化 deadlock-free 证明。

建议实现方式：

- 将坏点从 mesh 图中移除。
- 使用 BFS 找到 `src -> dst` 的最短可达路径。
- Packet 按 BFS 返回的简单路径转发。
- 使用 deterministic input selection，并限制 local 注入每 cycle 最多 1 个，避免持续注入压死绕行路径。

第二阶段测试矩阵：

第二阶段测试沿用第一阶段的 workload 形态，只在配置中增加 `failed_nodes`。坏点配置需要覆盖：坏点作为 source、坏点作为 destination、正常 packet 的默认 XY 路径经过坏点但存在绕行路径、坏点隔离导致不可达、多个坏点造成热点绕行压力。

| ID | 测试名 | 配置要点 | 期望结果 |
| --- | --- | --- | --- |
| F01 | one_to_all_each_node_with_fault | 对应 T01；配置多个 `failed_nodes`，依次选择 64 个节点作为 source；每个 source 向其他非自身节点各发 1 个 packet | 坏点 source 产生的 packet 标记 `source_failed`；坏点 destination 相关 packet 标记 `destination_failed`；其余可达 packet delivered，路径不经过坏点；不可达 packet 标记 `unreachable` |
| F02 | all_to_all_one_shot_with_fault | 对应 T02；多个坏点同时存在，且至少一个坏点位于常规 XY 热路径上 | 坏点 src/dst 相关 packet 有明确失败原因；其余可达 packet 全部完成；统计能看到绕行导致的 output stall、arbitration_lost 和热点链路变化 |
| F03 | repeated_all_to_all_with_fault | 对应 T03；重复执行 all-to-all，例如 repeat=10，并使用固定坏点配置 | 长时间运行下 packet id/path/status 稳定；无丢包或重复完成；可达 packet delivered，不可达或坏点相关 packet 只进入明确失败状态 |
| F04 | random_uniform_low_with_fault | 对应 T04；`duration=10000`，`injection_rate=0.01`，固定 `random_seed`，配置多个坏点 | 相同 seed 下 packet 总数、src/dst 序列、失败分类和统计结果一致；可达 packet 成功率 100%；P50/P90/P99 latency 可输出 |
| F05 | random_uniform_high_with_fault | 对应 T05；`duration=10000`，`injection_rate=0.20`，固定 `random_seed`，配置多个坏点和绕行压力路径 | 高负载下不 silent drop；可达未完成 packet 只允许在 `max_cycles` 结束时 timeout；统计能解释绕行瓶颈和背压 |
| F06 | repeated_hotspot_with_fault | 对应 T06；多个 source 重复发往同一个非坏点热点 destination，坏点布置在热点附近但保留可达绕行路径 | 热点和绕行路径相关统计显著升高；packet 最终 delivered 或按 max_cycles timeout；路径不经过坏点 |
| F07 | config_validation_with_fault | 对应 T07；非法坏点坐标、重复坏点、坏点隔离全部目的、坏点覆盖全部节点、非法 routing/fault 组合 | 构建或启动时报清晰错误，或对合法但不可达的 packet 给出 `unreachable`；不能 silent fallback |
| F08 | latency_sweep_with_fault | 在固定 all-to-all 或 random_uniform workload 上保持同一组 `failed_nodes`，分别设置不同 `x_link_latency/y_link_latency` | 可达 packet 的平均 latency 随 link latency 增大而增大；绕行选择和 hop 数在同一坏点配置下保持自洽；delivered packet 不经过坏点 |
| F09 | buffer_sweep_with_fault | 在固定 all-to-all 或 hotspot workload 上保持同一组 `failed_nodes`，分别设置不同 `buffer_depth` | 小 buffer 下 stall/backpressure/latency 上升；无 silent drop；失败分类不受 buffer 配置影响 |
| F10 | timeout_guard_with_fault | 使用高负载、绕行压力坏点配置，并故意设置较小 `max_cycles` | 未完成 packet 标记 timeout；已完成 packet 统计不被破坏；坏点 src/dst 和不可达 packet 仍给出明确失败原因 |

第二阶段通过条件：F01-F10 全部通过。统计中必须能区分 delivered、source_failed、destination_failed、unreachable、timeout、ttl_expired，并能按 packet 输出实际 path 以证明 delivered packet 没有经过坏点。

## 8. 第三阶段验收标准：端点事务模型

第三阶段在已经可正确传 packet 的 Mesh 上增加端点事务行为。GPU-HBM 只是事务来源的一种例子；在本项目内部，事务统一抽象为 requester 节点向 responder 节点发起 `read_request`，responder 处理后返回 `read_response`，requester 再处理并向 responder 发送 `store_request`。也就是说，第一阶段的单向 `src -> dst` packet 通信，在第三阶段扩展成同一对节点之间的三段往返通信。

基础事务流程：

```text
requester/source node
  -> read_request packet
responder/destination node
  -> responder_read_pipeline
  -> read_response packet
requester/source node
  -> requester_compute_pipeline
  -> store_request packet
responder/destination node
  -> store 接收完成
```

第一版不要求建模真实 cache line、burst、bank conflict、memory controller 或 GPU/HBM 微结构；packet 仍可以保持单 flit。重点是端点内部处理流水、请求/响应/写回关联、往返路径和事务级统计自洽。

必须实现：

- Packet 类型至少包含 `read_request`、`read_response`、`store_request`。
- 每个事务有唯一 `transaction_id`，同一事务内的 request、response、store 必须能关联。
- `read_request` 从 requester/source 节点发往 responder/destination 节点。
- responder 收到 `read_request` 后进入内部 read pipeline，延迟由配置决定；处理完成后向原 requester 发送 `read_response`。
- requester 收到 `read_response` 后进入内部 compute pipeline，延迟由配置决定；处理完成后向 responder 发送 `store_request`。
- responder 收到 `store_request` 后，该事务标记为完成。
- responder read pipeline 和 requester compute pipeline 必须有明确吞吐规则，例如每 cycle 接收 1 个新事务、pipeline latency 固定、pipeline depth 可配置或无限。
- 在 packet 级统计之外，增加 transaction 级统计：创建时间、read request 注入/到达、read response 注入/到达、store request 注入/到达、总 latency、网络 latency、端点处理 latency、状态。
- `max_cycles` 到达仍未完成的事务标记为 timeout；已经完成的 packet/transaction 统计不能被破坏。

建议实现方式：

- 保持网络层只负责传 packet，不在 router/link 中理解 transaction 语义。
- 在 endpoint 或 traffic 模块中维护事务状态机。
- 将 requester/responder 内部处理建模成独立 `SimObj` 或 endpoint 内部 next-state 队列，并遵守 `Work()/Xfer()` 两阶段语义。
- `read_response` 和 `store_request` 仍经过同一套 Mesh routing、buffer、arbitration 和 link latency。
- store 默认不需要 ack；如扩展 `store_ack`，必须在 README 和统计中说明完成定义。

事务状态至少包含：

```text
created
read_request_injected
read_request_arrived
responder_processing
read_response_injected
read_response_arrived
requester_compute
store_request_injected
store_request_arrived
completed
failed
timeout
```

第三阶段测试矩阵：

第三阶段测试原则上与第一阶段 T01-T07 一致：相同的 source/destination 组合和 traffic pattern，在第三阶段生成的是 transaction，而不是单个 packet。每个 transaction 会派生 `read_request`、`read_response`、`store_request` 三个 packet；不同点只在端点处理状态机和 transaction 级统计。

| ID | 测试名 | 配置要点 | 期望结果 |
| --- | --- | --- | --- |
| G01 | one_to_all_each_node_transactions | 对应 T01；依次选择 64 个节点作为 requester/source；每个 source 向其他 63 个节点各发 1 个 transaction | 每个 transaction 的 request、response、store 三个 packet 都 delivered；transaction completed；节点作为 requester/responder 都被覆盖 |
| G02 | all_to_all_one_shot_transactions | 对应 T02；64 个节点同时向其他 63 个节点各发 1 个 transaction | transaction created/completed 数量正确；三类 packet 都经过 mesh；统计中能看到并发、背压和仲裁影响 |
| G03 | repeated_all_to_all_transactions | 对应 T03；重复执行 all-to-all transaction，例如 repeat=10 | transaction id 与三个 packet id 关联稳定；无 transaction 丢失或重复完成；packet/transaction 统计累加正确 |
| G04 | random_uniform_low_transactions | 对应 T04；`duration=10000`，`transaction_injection_rate=0.01`，固定 `random_seed` | 相同 seed 下 transaction 序列和统计结果一致；成功率 100%；P50/P90/P99 transaction latency 可输出 |
| G05 | random_uniform_high_transactions | 对应 T05；`duration=10000`，`transaction_injection_rate=0.20`，固定 `random_seed` | 高负载下不丢 transaction；未完成 transaction 只允许在 `max_cycles` 结束时 timeout；统计能区分网络等待和端点处理等待 |
| G06 | repeated_hotspot_transactions | 对应 T06；多个 requester/source 重复向同一个 responder/destination 发起 transaction | 热点 responder 附近链路、responder pipeline queue、arbitration_lost 统计升高；transaction 最终 completed 或 timeout |
| G07 | config_validation_transactions | 对应 T07；非法 source/destination、非法 transaction pattern、非法 pipeline latency/throughput、非法 transaction rate | 构建或启动时报清晰错误，不能 silent fallback |

第三阶段通过条件：G01-G07 全部通过，统计中能同时解释 packet 级网络行为和 transaction 级端点行为。第三阶段可以与第二阶段坏点配置组合运行，但不作为第三阶段主测试矩阵的额外必选项。

## 9. 第四阶段：自主探索

第四阶段不强制统一实现内容，选择一个方向深入即可：

| 方向 | 示例 |
| --- | --- |
| 路由算法 | YX、random minimal、adaptive minimal、turn-model routing |
| 拓扑 | Torus、Ring、Tree、Fat-tree、Dragonfly 的简化模型 |
| 流量 | uniform random、hotspot、transpose、tornado、row/column sweep |
| 事务模型 | store ack、atomic、read-modify-write、多级端点处理流水、HBM bank/channel 简化模型 |
| 统计分析 | P50/P90/P99 packet/transaction latency、link utilization heatmap、拥塞定位报告 |
| 故障模型 | failed link、多个故障区域、恢复事件 |

第四阶段交付：实现说明、配置样例、结果报告，重点解释为什么结果合理。

## 10. TOML 配置

配置文件使用 TOML。当前框架采用构建期生成配置：CMake 调用 `tools/gen_configs.py`，将 TOML 生成 `mesh_config.h/.cpp`，再编译进 binary。运行时不传 TOML 文件。

示例：

```toml
[Network]
size = 8
x_link_latency = 1
y_link_latency = 2
buffer_depth = 8
max_cycles = 10000

[Routing]
algorithm = "xy"

[Traffic]
pattern = "one_to_all"
source = [0, 0]
destination = [7, 7]
packet_count = 63
injection_cycle = 0
random_seed = 1

[Transaction]
enabled = false
pattern = "read_response_store"
requester_nodes = [[0, 0], [0, 1]]
responder_nodes = [[7, 6], [7, 7]]
transaction_count = 128
transaction_injection_rate = 0.01
duration = 10000
responder_read_latency = 20
requester_compute_latency = 50
responder_pipeline_accept_per_cycle = 1
requester_pipeline_accept_per_cycle = 1

[Fault]
failed_nodes = [[3, 3]]
failed_links = [
  [[1, 1], [2, 1]]
]

[Output]
report_file = "results/mesh.report"
packet_trace = true
```

配置校验必须覆盖：

| 参数 | 要求 |
| --- | --- |
| `Network.size` | `>= 1`，第一阶段验收使用 8 |
| `x_link_latency/y_link_latency` | `>= 1` |
| `buffer_depth` | `>= 1` |
| `max_cycles` | `>= 1` |
| 坐标 | 必须在 `[0, N)` 范围内 |
| failed node | 必须在 `[0, N)` 范围内 |
| failed link | 两端必须相邻 |
| routing algorithm | 必须是已支持枚举值 |
| traffic pattern | 必须是已支持枚举值 |
| transaction pattern | 必须是已支持枚举值 |
| requester/responder node | 必须在 `[0, N)` 范围内，且不能是 failed node |
| `transaction_count` | `>= 0` |
| `transaction_injection_rate` | `[0, 1]` |
| `duration` | `>= 1` |
| `responder_read_latency/requester_compute_latency` | `>= 0` |
| pipeline accept per cycle | `>= 1` |

非法配置必须报错，不能 silent fallback。

## 11. 输出要求

每次运行至少输出：

| 文件 | 内容 |
| --- | --- |
| `summary.json` 或 `.report` | 全局 cycles、packet 数、成功率、平均 latency、吞吐 |
| `packet_trace.csv` | packet id、src、dst、cycle、状态、hop、path |
| `transaction_trace.csv` | transaction id、requester、responder、各阶段 cycle、状态、latency 分解 |
| `node_stats.csv` | 每个节点 injected、received、forwarded、queue depth、stall、arbitration_lost |
| `link_stats.csv` | 每条 link 的 flit_count、utilization、available、latency |

小规模 debug 建议支持按 packet 和 transaction 追踪。Packet 至少能打印：cycle、当前位置、目的地、routing 选择、buffer full、仲裁失败、到达或失败原因。Transaction 至少能打印：cycle、requester、responder、当前阶段、对应 packet id、pipeline 入队/出队、完成或失败原因。
