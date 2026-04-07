# taskpool

## 这个知识点是什么

这个目录不是单一语法点，而是一个“现代 C++ 小实战”：用 C++20 的并发工具实现一个简单线程池。

线程池本身是一个经典主题，因为它会把很多现代 C++ 关键能力串起来：

- 线程管理
- 任务队列
- 条件变量
- future/promise 风格结果获取
- 模板泛型调用封装
- RAII 资源管理
- 协作式停止

如果前面几个目录学的是“零件”，那这个目录更像“把零件组装成一个能工作的东西”。

## 为什么要用线程池

### 1. 避免每个任务都临时创建线程

如果每来一个任务就直接 `std::thread(...)`：

- 线程创建有成本
- 线程销毁有成本
- 任务很多时系统调度压力会很大

线程池的思路是：

- 先创建一批工作线程
- 后续任务直接扔进队列
- 工作线程循环取任务执行

这样通常更稳定，也更符合真实工程需求。

### 2. 统一管理并发任务

有了线程池后，你可以把“执行任务”这件事抽象成：

- 提交任务
- 返回 future
- 等待结果或异常

这比业务代码到处手写线程逻辑更容易维护。

### 3. 为异步工作提供基础设施

很多真实项目里，线程池不是最终目标，而是底层基础设施，例如：

- 后台任务处理
- 日志落盘
- 图片/文件处理
- 批量计算
- RPC/请求分发的一部分

## 比以前好在什么地方

### 相比“业务代码里直接开线程”

旧写法常见问题：

- 哪些线程什么时候结束，不清楚
- 异常传播困难
- 结果回收杂乱
- 重复样板代码很多

线程池把这些公共问题集中处理掉，业务代码只需要关心“我要提交什么任务”。

### 相比 `std::thread`

这个示例使用 `std::jthread`，它比 `std::thread` 更现代的一点在于：

- 自带更友好的生命周期管理
- 支持 `stop_token` 协作式停止

而 `std::thread` 的经典坑是：

- 忘记 `join` / `detach`
- 生命周期控制散乱
- 停止机制需要自己另外设计

### 相比“只传回调，不传结果”

老式线程封装里常常是“提交一个回调，执行完算完”，如果你还要拿返回值、处理异常，就很麻烦。

这个示例返回 `std::future<R>`，好处是：

- 可以拿到任务结果
- 可以阻塞等待
- 任务里抛出的异常会在 `future::get()` 时重新抛出

这使得异步任务和同步代码之间的边界更清晰。

## 本目录示例讲了什么

### 1. 用 `std::jthread` 创建工作线程

构造函数中创建多个工作线程，每个线程都进入 `worker_loop()` 持续等待任务。

这里使用 `std::jthread` 而不是 `std::thread`，是因为它更符合现代 C++ 的资源管理思路。

### 2. 用任务队列缓存待执行工作

提交的任务不会马上在调用线程执行，而是会被包装后放进队列，等待某个工作线程取走。

这个模型很经典：

- 生产者：提交任务的线程
- 消费者：工作线程

### 3. 用 `std::condition_variable` 做等待与唤醒

如果队列为空，工作线程不会空转占 CPU，而是进入等待状态。

当：

- 有新任务提交
- 或线程池开始关闭

条件变量就会唤醒工作线程。

### 4. 用 `std::packaged_task` + `std::future` 返回结果

`submit()` 不是简单地把函数塞进队列，而是先包装成可异步取结果的任务。

这样调用方就能：

- 得到返回值
- 感知异常
- 决定何时等待

### 5. 用模板支持任意可调用对象

`submit()` 接受：

- Lambda
- 函数对象
- 普通函数
- 带参数的可调用目标

这里背后用到了现代 C++ 模板工具，例如：

- `std::invoke_result_t`
- 完美转发
- `std::apply`
- `std::invoke`

这说明现代 C++ 的泛型能力不只是“写模板”，而是能把接口做得既通用又自然。

## 为什么这个实现值得学习

因为它同时体现了很多现代 C++ 的设计思想。

### 第一，RAII 思想

线程池对象负责管理自身资源。  
析构时会走 `shutdown()`，而线程对象本身也有自己的生命周期管理。

这比“线程和任务全靠外部手工记得收尾”安全很多。

### 第二，异常传播不是靠日志糊弄过去

任务内部抛异常后，不是简单打印一下就算了，而是通过 `future` 传回调用方。

这比老式“线程里出错只能自己吞掉或打印”的方式更适合工程代码。

### 第三，停止是协作式的

这里用到了 `stop_token` 思想。  
现代并发越来越强调：

- 不要粗暴强杀线程
- 而是发出停止请求，让线程在合适的时机退出

这通常更安全，也更容易维护。

## 文件说明

- `taskpool.hpp`：线程池实现
- `main.cpp`：演示任务提交、结果获取、异常传播

## 建议结合代码重点阅读的地方

### `submit()`

这是整个线程池最值得读的函数之一。

它做了几件关键事情：

1. 接收任意可调用对象和参数
2. 通过转发保留参数语义
3. 把任务包装成 `packaged_task`
4. 放入任务队列
5. 返回 future 给调用方

如果你把这个函数读透，模板、future、异步任务这几块会串起来很多。

### `worker_loop()`

这是工作线程的核心循环。

重点理解：

- 为什么要在锁内等待条件变量
- 为什么取出任务后要尽快释放锁
- 为什么退出条件要同时考虑停止标志和队列是否为空

### `shutdown()`

理解这个函数时，要特别注意“关闭线程池”和“丢不丢剩余任务”之间的关系。

当前实现的策略是：

- 设置停止标志
- 唤醒工作线程
- 请求停止
- 让线程把队列里的剩余任务处理完后退出

这是比较温和的一种关闭策略。

## `taskpool.hpp` 里标准库函数逐个详解

这一节专门对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp) 来看。  
目标不是只说“它是什么”，而是说清楚：

- 这个标准库类型或函数是干什么的
- 它在当前代码里具体起什么作用
- 为什么这里要这样用
- 如果换成旧写法，会差在哪

为了方便对照，下面按代码出现顺序来讲。

### 头文件部分

#### `#include <condition_variable>`

提供 `std::condition_variable`。

它的用途是：

- 让线程在条件不满足时睡眠
- 条件满足后再被唤醒

在这个线程池里，它解决的是“工作线程不能一直空转占 CPU”这个问题。  
如果没有条件变量，最原始的做法通常是：

- `while(true)` 死循环
- 不停检查队列有没有任务

这种做法叫忙等或者轮询，问题是：

- 白白浪费 CPU
- 空闲时也持续占资源
- 线程越多越明显

而 `condition_variable` 的现代思路是：

- 没任务就睡
- 有任务再醒

这在并发编程里是非常核心的工具。

#### `#include <cstddef>`

主要提供 `std::size_t`。

`std::size_t` 是无符号整数类型，常用于：

- 容器大小
- 下标
- 元素个数

这里的 `thread_count` 用它很自然，因为线程数量本来就是“非负计数值”。

#### `#include <deque>`

提供 `std::deque`。

线程池里 `tasks_` 被定义成：

```cpp
std::deque<std::function<void()>> tasks_;
```

为什么这里用 `deque` 而不是 `vector`？

因为这个任务队列的行为很像“队头取出、队尾插入”的双端队列：

- 新任务通常放到尾部
- 工作线程从头部取任务

`deque` 在头尾插入/删除都比较合适，而 `vector` 如果频繁 `pop_front()` 会很不方便，因为前端删除会导致整体搬移。

所以这里选择 `deque` 很符合“任务队列”的访问模式。

#### `#include <functional>`

这里最关键的是 `std::function` 和 `std::invoke`。

`std::function<void()>` 用来统一存储“可调用任务”。  
线程池接收的任务来源可能很多：

- Lambda
- 普通函数
- 仿函数对象

但工作线程取任务执行时，希望统一成“无参数、可直接调用”的形态。  
`std::function<void()>` 正好提供这种类型擦除能力。

代价是会有一点运行时开销，但换来的是接口统一和实现简洁。

#### `#include <future>`

这里主要涉及：

- `std::future`
- `std::packaged_task`

这是整个线程池里非常关键的一组工具。

它们的组合解决的是：

- 异步任务怎么返回结果
- 异步任务里的异常怎么传回来

老式线程代码里，经常只能：

- 手动写共享变量
- 手动加锁
- 手动通知

而 `future` / `packaged_task` 把“结果稍后可取”这件事标准化了。

#### `#include <mutex>`

提供：

- `std::mutex`
- `std::lock_guard`
- `std::unique_lock`

线程池里多个线程会同时访问任务队列和停止标志，所以必须同步。  
否则就会出现数据竞争，程序行为未定义。

#### `#include <stop_token>`

提供 `std::stop_token`。

这是 C++20 里比较新的协作式停止工具。  
它的思想不是“强制把线程杀掉”，而是：

- 外部发出停止请求
- 线程自己在合适的检查点退出

这比粗暴终止线程安全得多。

#### `#include <thread>`

这里最重要的是：

- `std::jthread`
- `std::thread::hardware_concurrency()`

`std::jthread` 是现代 C++ 更推荐的线程类型，它比 `std::thread` 多了：

- 更自动的资源管理
- 内建停止协作支持

#### `#include <tuple>`

这里主要用到 `std::make_tuple` 和 `std::apply`。

因为 `submit()` 接收的是“一个函数 + 一组参数”，而线程池内部最终想把它们包装成一个“稍后无参执行”的任务。

把参数先收进 tuple，再在执行时解包，是非常常见也非常现代的做法。

#### `#include <type_traits>`

主要用到 `std::invoke_result_t`。

它的作用是：在编译期推导“这个可调用对象用这些参数调用之后，返回类型是什么”。

这样 `submit()` 就能自动返回：

```cpp
std::future<真正返回类型>
```

这就是泛型接口“看起来像手写特化一样自然”的关键之一。

#### `#include <utility>`

这里主要用到：

- `std::forward`
- `std::move`

它们都是现代 C++ 中对象转移和参数转发的关键工具。

#### `#include <vector>`

用来存放工作线程：

```cpp
std::vector<std::jthread> workers_;
```

因为线程池持有的是“一组线程”，而不是队列式访问，所以 `vector` 很合适。

#### `#include <stdexcept>`

提供 `std::runtime_error`。

当线程池已经进入停止状态时，再提交新任务是不合法的。  
这里直接抛异常，是一种很明确的接口表达方式。

比起“静默失败”“返回一个模糊状态值”，抛异常更容易让误用暴露出来。

### 构造函数里的标准库函数

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L18)。

#### `std::thread::hardware_concurrency()`

出现在默认参数位置：

```cpp
explicit ThreadPool(std::size_t thread_count = std::thread::hardware_concurrency())
```

它的含义是：询问当前硬件大致支持多少并发线程。

要注意两点：

- 它返回的是“建议值”或“提示值”
- 它可能返回 `0`

所以当前代码紧接着做了兜底：

```cpp
if (thread_count == 0) {
    thread_count = 1;
}
```

这就是比较稳妥的写法。

#### `workers_.reserve(thread_count)`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L23)。

`reserve()` 的作用是给 `vector` 预留容量，避免后续不断扩容。

在这里它的意义主要有两点：

- 提前分配足够空间，减少扩容次数
- 让后面的 `emplace_back()` 更平稳

虽然 `std::jthread` 是可移动的，但预留容量仍然是好习惯，因为线程对象涉及系统资源，少一些不必要的搬移通常更安心。

#### `workers_.emplace_back(...)`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L25)。

`emplace_back` 会在容器尾部原地构造元素。  
这里它直接在 `vector` 里构造一个 `std::jthread`。

相比先构造临时对象再 `push_back`，`emplace_back` 往往更直接。

#### `std::jthread([this](std::stop_token stoken) { ... })`

这是非常值得细看的地方。

这里传给 `jthread` 的是一个 Lambda，可调用签名接收 `std::stop_token`：

```cpp
[this](std::stop_token stoken) {
    worker_loop(stoken);
}
```

`std::jthread` 有一个很现代的特性：

- 如果你传入的可调用对象能接收 `std::stop_token`
- 那么 `jthread` 会自动把对应的 stop token 传进去

这就是为什么这里不用自己手动创建停止标志对象。

#### Lambda 捕获 `[this]`

虽然这不是标准库函数，但这里顺手解释一下很有必要。  
它表示 Lambda 需要访问当前线程池对象，所以捕获 `this` 指针，然后调用成员函数 `worker_loop(stoken)`。

### `shutdown()` 里的标准库函数

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L41)。

#### `std::lock_guard lock(mutex_)`

这是最基础的 RAII 加锁工具。

特点：

- 构造时加锁
- 作用域结束时自动解锁
- 不能手动中途解锁

这里很适合 `shutdown()` 开头这段短临界区，因为逻辑很简单：

- 检查 `stopping_`
- 如果没停过，就设置为 `true`

这种短小、线性的加锁逻辑，`lock_guard` 比 `unique_lock` 更轻更直接。

#### `cv_.notify_all()`

通知所有等待在这个条件变量上的线程。

这里调用了两次：

1. 设置 `stopping_ = true` 之后先唤醒一次
2. 对每个 `jthread` 调用 `request_stop()` 后再唤醒一次

为什么不是 `notify_one()`？

因为线程池里可能有多个工作线程都在睡眠。  
关闭线程池时，我们希望所有等待线程都醒来，重新检查退出条件，所以要用 `notify_all()`。

#### `t.request_stop()`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L53)。

这是 `std::jthread` 提供的协作式停止请求接口。

它不会强制终止线程，而是：

- 把对应 stop state 标记为“已请求停止”
- 让线程里持有的 `stop_token` 能观察到这个状态

随后工作线程通过：

```cpp
stoken.stop_requested()
```

来判断是否该退出。

这就是现代 C++ 很强调的“协作式取消”。

### `submit()` 里的标准库函数

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L59)。

这是整个头文件里标准库能力最密集的区域。

#### `std::invoke_result_t<F, Args...>`

对应返回类型和别名定义：

```cpp
-> std::future<std::invoke_result_t<F, Args...>>
using R = std::invoke_result_t<F, Args...>;
```

它的作用是：推导 `f(args...)` 的返回类型。

比如：

- 如果任务返回 `int`，那 `R` 就是 `int`
- 如果任务返回 `std::string`，那 `R` 就是 `std::string`

这样 `submit()` 对外就能返回正确的 `std::future<R>`。

相比老式手写模板特化，这种写法：

- 更泛化
- 更少样板代码
- 更符合现代 C++ 的“自动推导”风格

#### `std::forward<F>(f)` 和 `std::forward<Args>(args)...`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L65) 到 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L66)。

这是完美转发。

它的意义是：尽量保留调用方传入参数的原始值类别。

为什么重要？

因为任务和参数可能是：

- 左值
- 右值
- 可移动但不可复制的对象

如果这里不使用 `forward`，而是简单复制，可能会：

- 额外拷贝
- 丢失 move 机会
- 甚至让某些类型根本无法提交

#### `std::make_tuple(...)`

它把那一串参数打包成一个 tuple。

为什么要这么做？

因为线程池内部最终需要保存一个“将来某时再执行”的无参任务。  
那就必须先把原始参数保存起来。

而 tuple 正好适合“保存一组异构参数”。

#### `std::apply(...)`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L67)。

`apply` 的作用是：把一个 tuple 里的元素解包，作为参数传给某个可调用对象。

可以把它理解成：

- `tuple` 负责“装起来”
- `apply` 负责“拆开调用”

这在现代模板代码里非常常见。

#### `std::invoke(...)`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L69)。

`invoke` 是标准库统一调用入口。  
它能处理的不只是普通函数，还包括：

- 函数对象
- Lambda
- 成员函数指针
- 成员对象指针

这里使用它而不是直接写 `func(...)`，是因为线程池希望尽可能支持各种可调用对象。

这正是“泛型接口”的现代写法。

#### `std::move(func)`

这里的语义是：执行任务时，把已经保存下来的可调用对象作为可移动资源交给 `invoke`。

这很合理，因为这个 `bound_task` 本来就是“一次性任务包装”。  
任务执行完，这个内部 `func` 通常也不会再被用到。

#### `std::move(tup)`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L71)。

这里表示：把保存下来的参数包移动进 `apply` 的调用链。

这样如果 tuple 里存的是可移动对象，就能把资源自然转交给最终任务，而不是被迫复制。

#### `std::make_shared<std::packaged_task<R()>>(...)`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L75)。

这句很关键，可以拆成两层看。

第一层，`std::packaged_task<R()>`

它表示一个“可调用一次、并且能把结果写入共享状态”的任务包装器。  
调用它时：

- 如果任务成功，结果会被写入 future 对应的共享状态
- 如果任务抛异常，异常也会被写进去

第二层，`std::make_shared`

为什么还要放进 `shared_ptr`？

因为这个包装任务需要跨越多个作用域：

- `submit()` 里创建
- 之后被放进队列
- 最后由某个工作线程取出执行

用 `shared_ptr` 可以很方便地让队列里的闭包安全持有它，直到执行结束。

#### `task_ptr->get_future()`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L76)。

这是从 `packaged_task` 拿到与之关联的 `future`。

这个 `future` 会返回给调用方。  
调用方以后就可以：

- `get()` 结果
- 等待任务完成
- 捕获任务内部抛出的异常

这一步把“后台执行”和“前台取结果”连接起来了。

#### `std::lock_guard lock(mutex_)`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L79)。

这里再次使用 `lock_guard` 保护任务队列和停止标志。

原因很直接：

- 多个线程可能同时提交任务
- 工作线程也可能同时从队列取任务

所以访问共享状态时必须加锁。

#### `throw std::runtime_error(...)`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L81)。

当线程池已经停止时，再提交任务是接口误用。  
这里抛出 `runtime_error`，比静默忽略更合理，因为：

- 调用者能立刻知道自己用错了
- 错误不会悄悄吞掉

#### `tasks_.emplace_back(...)`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L84)。

作用是在队列尾部放入一个新任务。

这里放进去的不是原始 `packaged_task`，而是一个 Lambda：

```cpp
[task_ptr]() mutable {
    (*task_ptr)();
}
```

这么做的好处是：

- 队列统一存储 `std::function<void()>`
- 工作线程拿到后只要直接调用即可

也就是说，所有复杂的类型差异都在进入队列前被抹平了。

#### `(*task_ptr)()`

这表示调用 `packaged_task` 自身。

调用时它会执行先前包装好的任务，并把结果或异常写进共享状态。  
这是 `future` 能在外部拿到结果的根源。

#### `cv_.notify_one()`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L89)。

提交一个新任务后，只需要唤醒一个工作线程去取任务，所以这里用 `notify_one()`。

为什么不是 `notify_all()`？

因为这里只新增了一个任务。  
如果把所有睡眠线程都叫醒，会产生不必要的争抢和上下文切换。

这就是条件变量使用里很经典的一个原则：

- 关闭或全局状态变化，常用 `notify_all`
- 新增单个工作，常用 `notify_one`

### `thread_count()` 里的标准库函数

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L93)。

#### `workers_.size()`

返回 `vector` 里线程对象的数量。

之所以可以直接返回这个值，是因为线程池一旦构造完成，`workers_` 的数量就固定了。

这也说明一个设计事实：

- 当前线程池不支持动态增减工作线程

这个实现更适合用来学习基础机制，而不是作为完整工业级线程池。

### `worker_loop()` 里的标准库函数

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L98)。

#### `std::function<void()> task;`

先定义一个局部任务对象，用来接住从队列里取出来的任务。

这里把任务取到锁外执行，有一个很重要的原因：

- 执行用户任务时不应该一直持有队列锁

否则会导致：

- 其他线程无法提交任务
- 其他工作线程无法取任务
- 整个线程池并行度大幅下降

#### `std::unique_lock lock(mutex_)`

这里没有用 `lock_guard`，而是用 `unique_lock`，原因是：

- `condition_variable::wait()` 要求配合 `unique_lock`
- 它支持更灵活的锁管理

这是标准库接口设计决定的，也是并发代码里一个常见搭配：

- 简单临界区：`lock_guard`
- 需要等待条件变量：`unique_lock`

#### `cv_.wait(lock, predicate)`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L104)。

这是条件变量最推荐的用法之一。

它的语义不是简单“睡一下”，而是：

1. 如果条件不满足，就释放锁并进入等待
2. 被唤醒后重新加锁
3. 再次检查谓词
4. 条件满足才真正继续往下走

为什么要传谓词？

因为条件变量可能出现伪唤醒，也就是：

- 线程醒了
- 但你真正想等的条件其实还没满足

所以正确写法一定是“醒来后再次检查条件”。  
带谓词的 `wait` 已经帮你把这套模式封装好了。

#### `stoken.stop_requested()`

对应谓词和退出判断里的 stop 检查。

它的作用是查询这个线程是否收到停止请求。

这里它参与两个地方：

- 决定是否应该从等待里醒来
- 决定当前线程是否该退出循环

这就是 `request_stop()` 和 `stop_token` 配合起来的地方。

#### `tasks_.empty()`

判断队列是否为空。

这里反复检查它，是因为线程池的退出策略不是“只要收到 stop 就立刻放弃队列”，而是：

- 如果队列里还有任务，优先把剩余任务处理掉
- 队列空了再退出

这是一种比较温和的 draining 策略。

#### `tasks_.front()`

取出队头任务但暂时不删除。

由于队列语义通常是先进先出，这里选择从前端取任务很自然。

#### `std::move(tasks_.front())`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L113)。

任务对象通常不可避免会有一定封装成本，所以这里选择 move 而不是 copy。

这样做的意义是：

- 避免不必要复制
- 把队列里的任务所有权转交给当前工作线程的局部变量

这非常符合现代 C++ 的“资源转移”思路。

#### `tasks_.pop_front()`

把刚才已经取走的队头任务从队列里删除。

这和 `front()` 配合使用，构成标准的队列消费模式。

#### `task()`

对应 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp#L120)。

这里真正执行任务。

注意这个调用发生在锁外，这是一个非常关键的并发设计点。  
如果你把它放在锁内执行，就会导致：

- 用户任务执行多久，锁就被占多久
- 整个线程池吞吐量显著下降
- 甚至容易形成意料之外的阻塞链

所以现代并发代码里一个很重要的习惯是：

- 在锁内只做最小共享状态操作
- 把耗时工作尽量移到锁外

### 成员变量里的标准库类型

#### `std::vector<std::jthread> workers_`

表示线程池持有的一组工作线程。

`vector` 适合顺序存放固定数量线程，`jthread` 适合自动管理线程生命周期。

#### `std::deque<std::function<void()>> tasks_`

表示待执行任务队列。

这里有两个设计取舍：

- 用 `deque` 表达队列结构
- 用 `function<void()>` 做任务类型擦除

它们都不是“零成本”的，但都换来了实现直观和接口统一。

#### `std::mutex mutex_`

保护共享状态：

- `tasks_`
- `stopping_`

只要多个线程会同时读写共享数据，就必须引入同步原语。

#### `std::condition_variable cv_`

负责让工作线程在“无任务时休眠、有任务时唤醒”。

#### `bool stopping_ = false`

虽然这不是标准库函数，但它和上面的同步原语共同构成线程池状态机。

它表达的是“线程池是否进入停止流程”。

配合 `stop_token` 一起看，可以理解成：

- `stopping_`：线程池级别的停止状态
- `stop_token`：线程级别可观察到的停止请求

## 怎么用这一节来学

推荐你把 [taskpool.hpp](/home/bs/code/moderncpp/taskpool/taskpool.hpp) 和这一节并排看。

阅读顺序可以这样：

1. 先只看构造函数，理解线程是怎么创建的
2. 再看 `submit()`，理解任务怎么包装成 future
3. 再看 `worker_loop()`，理解任务怎么被取出执行
4. 最后看 `shutdown()`，理解生命周期怎么收尾

如果你能把这一节里的这些标准库函数都真正串起来，那你对现代 C++ 并发和泛型工具的理解会前进一大步。

## 编译命令

```bash
g++ -std=c++20 -pthread -Wall -Wextra -Wpedantic taskpool/main.cpp -o taskpool/demo
```

## 运行命令

```bash
./taskpool/demo
```

## 运行时建议观察

- 普通任务是如何通过 `future` 返回结果的
- 带参数任务是如何被提交的
- 抛异常的任务为什么没有导致工作线程直接崩掉
- 为什么异常会在 `get()` 的时候被主线程感知到

## 学习这个知识点时要建立的直觉

线程池真正难的地方，不是“开几个线程”，而是这些工程问题：

- 生命周期谁负责？
- 停止策略是什么？
- 队列如何同步？
- 异常怎么传回来？
- 任务结果怎么拿？

现代 C++ 的价值就在于，它给了我们一套更像“语言和库共同支持”的做法，而不是一切都自己手搓。

## 进一步练习建议

1. 给线程池加上队列容量上限，思考队列满了如何处理。
2. 增加 `submit_detached()`，支持不关心返回值的任务。
3. 给工作线程打印线程编号，观察任务分发情况。
4. 思考如果任务内部再提交任务，会不会有潜在问题。
