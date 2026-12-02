// ts2x-generated: DO NOT EDIT.
#ifndef TS2X_RUNTIME_CQ_OWNERSHIP_H
#define TS2X_RUNTIME_CQ_OWNERSHIP_H
#include <initializer_list>
#include <mutex>
#include <stdexcept>
#include <unordered_map>

// Process-wide infrastructure identity. Deliberately independent of a target's
// configurable Domain/Foundation namespace and free of gRPC dependencies.
namespace ts2x::runtime {
class CompletionQueueOwner final {
   public:
    CompletionQueueOwner() = default;
    CompletionQueueOwner(const CompletionQueueOwner&) = delete;
    CompletionQueueOwner& operator=(const CompletionQueueOwner&) = delete;
    ~CompletionQueueOwner() {
        std::lock_guard<std::mutex> lock(mutex());
        for (auto queue : {client_, server_}) {
            auto found = owners().find(queue);
            if (found != owners().end() && found->second == this)
                owners().erase(found);
        }
    }
    void claim(void* client, void* server) {
        std::lock_guard<std::mutex> lock(mutex());
        for (auto queue : {client, server}) {
            auto found = owners().find(queue);
            if (queue && found != owners().end() && found->second != this)
                throw std::invalid_argument("completion queue already belongs to another RemoteRuntime");
        }
        try {
            for (auto queue : {client, server})
                if (queue)
                    owners().emplace(queue, this);
        } catch (...) {
            for (auto queue : {client, server}) {
                auto found = owners().find(queue);
                if (found != owners().end() && found->second == this)
                    owners().erase(found);
            }
            throw;
        }
        client_ = client;
        server_ = server;
    }

   private:
    static std::mutex& mutex() {
        static std::mutex value;
        return value;
    }
    static std::unordered_map<void*, CompletionQueueOwner*>& owners() {
        static std::unordered_map<void*, CompletionQueueOwner*> value;
        return value;
    }
    void* client_ = nullptr;
    void* server_ = nullptr;
};
} // namespace ts2x::runtime
#endif
