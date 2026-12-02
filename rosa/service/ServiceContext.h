// ts2x-generated: DO NOT EDIT.
#pragma once

namespace rosa::service {

class ServiceContext {
   protected:
    ServiceContext() = default;

   public:
    ServiceContext(const ServiceContext&) = delete;
    ServiceContext& operator=(const ServiceContext&) = delete;
    ServiceContext(ServiceContext&&) = delete;
    ServiceContext& operator=(ServiceContext&&) = delete;
    virtual ~ServiceContext() = default;

    virtual void todo() = 0;
};

} // namespace rosa::service
