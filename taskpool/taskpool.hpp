#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <future>
#include <mutex>
#include <optional>
#include <stop_token>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#include <stdexcept>

class ThreadPool {
public:
    explicit ThreadPool(std::size_t thread_count = std::thread::hardware_concurrency()) {
        if (thread_count == 0) {
            thread_count = 1;
        }

        workers_.reserve(thread_count);
        for (std::size_t i = 0; i < thread_count; ++i) {
            workers_.emplace_back([this](std::stop_token stoken) {
                worker_loop(stoken);
            });
        }
    }

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    ThreadPool(ThreadPool&&) = delete;
    ThreadPool& operator=(ThreadPool&&) = delete;

    ~ThreadPool() {
        shutdown();
    }

    void shutdown() {
        {
            std::lock_guard lock(mutex_);
            if (stopping_) {
                return;
            }
            stopping_ = true;
        }

        cv_.notify_all();

        for (auto& t : workers_) {
            t.request_stop();
        }

        cv_.notify_all();
    }

    template <class F, class... Args>
    auto submit(F&& f, Args&&... args)
        -> std::future<std::invoke_result_t<F, Args...>>
    {
        using R = std::invoke_result_t<F, Args...>;

        auto bound_task = [func = std::forward<F>(f),
                           tup = std::make_tuple(std::forward<Args>(args)...)]() mutable -> R {
            return std::apply(
                [&func](auto&&... unpacked) -> R {
                    return std::invoke(std::move(func), std::forward<decltype(unpacked)>(unpacked)...);
                },
                std::move(tup)
            );
        };

        auto task_ptr = std::make_shared<std::packaged_task<R()>>(std::move(bound_task));
        std::future<R> fut = task_ptr->get_future();

        {
            std::lock_guard lock(mutex_);
            if (stopping_) {
                throw std::runtime_error("ThreadPool is stopping; cannot submit new tasks.");
            }

            tasks_.emplace_back([task_ptr]() mutable {
                (*task_ptr)();
            });
        }

        cv_.notify_one();
        return fut;
    }

    std::size_t thread_count() const noexcept {
        return workers_.size();
    }

private:
    void worker_loop(std::stop_token stoken) {
        while (true) {
            std::function<void()> task;

            {
                std::unique_lock lock(mutex_);
                cv_.wait(lock, [this, &stoken] {
                    return stopping_ || stoken.stop_requested() || !tasks_.empty();
                });

                if ((stopping_ || stoken.stop_requested()) && tasks_.empty()) {
                    return;
                }

                if (!tasks_.empty()) {
                    task = std::move(tasks_.front());
                    tasks_.pop_front();
                } else {
                    continue;
                }
            }

            task();
        }
    }

private:
    std::vector<std::jthread> workers_;
    std::deque<std::function<void()>> tasks_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    bool stopping_ = false;
};