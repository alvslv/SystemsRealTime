#include <iostream>
#include <atomic>
#include <vector>
#include <limits>
#include <algorithm>
#include <cstdint>
#include <thread>
#include <chrono>
#include <random>
#include <cmath>

struct Position {
    double x;
    double y;
};

namespace lf {

    template<typename T>
    struct Node {
        typedef Node<T>* NodePtr;

        T data;
        NodePtr next;
        uint64_t version;
    };

    template<typename T>
    class LockFreeVersionedStack {
    public:
        typedef Node<T>* NodePtr;
        typedef std::atomic<Node<T>*> AtomicNodePtr;
        typedef std::atomic_uint AtomicVersion;

        LockFreeVersionedStack(size_t readers_num) : subs_num_(readers_num) {
            stack_.head.store(nullptr);
            stack_.version.store(0);
            stop_flag_.store(false);
            subscribers_ = new AtomicVersion[readers_num];
            for (size_t i = 0; i < readers_num; i++) {
                subscribers_[i].store(0);
            }
        }

        ~LockFreeVersionedStack() {
            while (pop());
            for (auto& node : trash_) {
                delete node;
            }
            delete[] subscribers_;
        }

        bool subscribe(const unsigned int& id, NodePtr& stack_ptr) {
            auto& sub = subscribers_[id];
            while (sub.load(std::memory_order_relaxed) == stack_.version.load(std::memory_order_relaxed)) {
                if (stop_flag_) {
                    return false;
                }
            }
            auto readed_version = sub.load();
            while (!sub.compare_exchange_strong(readed_version, stack_.version)) {
                if (stop_flag_) {
                    return false;
                }
            }
            stack_ptr = stack_.head.load();
            return true;
        }

        void unsubscribe(const unsigned int& id) {
            subscribers_[id].store(0);
        }

        void push(T value) {
            NodePtr new_node = new Node<T>;
            new_node->data = std::move(value);
            new_node->next = stack_.head.load();
            new_node->version = stack_.version.load() + 1;

            stack_.head.store(new_node);
            ++(stack_.version);
        }

        bool pop() {
            NodePtr old_node = stack_.head.load();
            if (old_node == nullptr) {
                return false;
            }

            NodePtr new_first_node = old_node->next;
            if (new_first_node != nullptr) {
                new_first_node->version = stack_.version.load() + 1;
            }

            stack_.head.store(new_first_node);
            ++(stack_.version);

            update_trash(old_node);
            return true;
        }

        void stop() {
            stop_flag_.store(true);
        }

        bool is_stopped() {
            return stop_flag_.load();
        }

        unsigned int last_version() {
            return stack_.version.load();
        }

    private:
        void update_trash(NodePtr old_node) {
            trash_.push_back(old_node);

            uint64_t min_version = (std::numeric_limits<uint64_t>::max)();
            for (size_t i = 0; i < subs_num_; ++i) {
                auto version = subscribers_[i].load();
                if (version == 0) {
                    continue;
                }
                min_version = std::min<uint64_t>(min_version, version);
            }

            for (size_t i = 0; i < trash_.size();) {
                if (trash_[i]->version < min_version) {
                    delete trash_[i];
                    trash_.erase(trash_.begin() + i);
                } else {
                    ++i;
                }
            }
        }

        struct VersionedHead {
            AtomicVersion version;
            AtomicNodePtr head;
        };

        VersionedHead stack_;
        AtomicVersion* subscribers_;
        size_t subs_num_;

        std::vector<NodePtr> trash_;
        std::atomic_bool stop_flag_;
    };

}

double calc_y(double x) {
    return -(x * x) + 4.0 * x;
}

bool check_consistency(lf::Node<Position>* head, double h, double eps) {
    if (head == nullptr) {
        return true;
    }

    lf::Node<Position>* curr = head;
    lf::Node<Position>* prev = nullptr;

    while (curr != nullptr) {
        double x = curr->data.x;
        double y = curr->data.y;

        if (!std::isfinite(x) || !std::isfinite(y)) {
            return false;
        }

        if (x < -eps || x > 4.0 + eps) {
            return false;
        }

        if (std::fabs(y - calc_y(x)) > eps) {
            return false;
        }

        if (prev != nullptr) {
            double step = prev->data.x - x;
            if (std::fabs(step - h) > eps) {
                return false;
            }
        }

        prev = curr;
        curr = curr->next;
    }

    return true;
}

int main() {
    const int N = 100;
    const double h = 4.0 / N;
    const double eps = 1e-9;
    const size_t readers_count = 4;
    const int duration_sec = 10;
    const unsigned int seed = 42;

    lf::LockFreeVersionedStack<Position> stack(readers_count);

    std::atomic<uint64_t> written_versions{0};
    std::vector<uint64_t> read_versions(readers_count, 0);
    std::vector<uint64_t> error_counts(readers_count, 0);

    std::thread writer([&]() {
        std::mt19937 gen(seed);
        std::uniform_int_distribution<int> dist(1, 15);

        int current_index = 0;

        while (!stack.is_stopped()) {
            int add_count = dist(gen);
            for (int i = 0; i < add_count && current_index <= N && !stack.is_stopped(); ++i) {
                double x = 4.0 * current_index / N;
                Position pos{x, calc_y(x)};
                stack.push(pos);
                written_versions++;
                current_index++;
            }

            int del_count = dist(gen);
            for (int i = 0; i < del_count && current_index > 0 && !stack.is_stopped(); ++i) {
                if (stack.pop()) {
                    written_versions++;
                    current_index--;
                }
            }
        }
    });

    std::vector<std::thread> readers;
    for (size_t id = 0; id < readers_count; ++id) {
        readers.emplace_back([&, id]() {
            while (!stack.is_stopped()) {
                lf::Node<Position>* head = nullptr;
                if (stack.subscribe(id, head)) {
                    bool ok = check_consistency(head, h, eps);
                    read_versions[id]++;
                    if (!ok) {
                        error_counts[id]++;
                    }
                    stack.unsubscribe(id);
                }
            }
        });
    }

    std::this_thread::sleep_for(std::chrono::seconds(duration_sec));
    stack.stop();

    writer.join();
    for (auto& t : readers) {
        t.join();
    }

    std::cout << "Duration: " << duration_sec << " sec" << std::endl;
    std::cout << "Step N = " << N << ", h = " << h << ", seed = " << seed << std::endl;
    std::cout << "Written versions: " << written_versions.load() << std::endl;
    std::cout << "Last stack version: " << stack.last_version() << std::endl;

    for (size_t id = 0; id < readers_count; ++id) {
        std::cout << "Reader " << id << ": read = " << read_versions[id]
                  << ", errors = " << error_counts[id] << std::endl;
    }

    return 0;
}
