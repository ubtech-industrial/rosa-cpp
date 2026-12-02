// ts2x-generated: DO NOT EDIT.
#pragma once
#include <memory>

namespace rosa {
namespace detail {
// The host enqueues this preallocated node without copying a user function.
// next belongs exclusively to the host executor's queue. A node cannot be
// submitted twice before it is removed from that queue.
// The queue synchronizes publication with claiming a task. Each worker retains
// its shared_ptr until run() returns. A task may publish its next batch before
// returning; after that publication it must not access delivery state again.
class CallbackTask {
   public:
    virtual ~CallbackTask() = default;
    virtual void run() noexcept = 0;
    std::shared_ptr<CallbackTask> next;
};
} // namespace detail
} // namespace rosa
