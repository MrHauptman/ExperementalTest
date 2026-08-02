#include <mutex>
#include <condition_variable>
#include <vector>
#include <utility>
template <typename Container>
class ThreadSafeQueue{
public:
    using ValueType = typename Container::value_type;

    void push_batch(std::vector<ValueType>&& items){
        std::lock_guard<std::mutex> lock(mutex_);
        for(auto&& item:items){
            container_.push_back(std::move(item));
        }
        cv_read_.notify_all();
    }
    bool pop_batch(size_t count, std::vector<ValueType>& out_items, const std::atomic <bool>& force_stop) {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_read_.wait(lock, [this, count, &force_stop]() {
            return container_.size() >= count || force_stop.load();
        });


        if (container_.size() < count && force_stop.load()) {
            return false;
        }

        out_items.clear();
        out_items.reserve(count);

        auto it = container_.begin();
        for (size_t i = 0; i < count && it != container_.end(); ++i) {
            out_items.push_back(std::move(*it));
            it = container_.erase(it);
        }

        return true;
    }
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return container_.size();
    }

    void wake_all() {
        cv_read_.notify_all();
    }

private:
    Container container_;
    mutable std::mutex mutex_;
    std::condition_variable cv_read_;
};
