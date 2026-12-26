#include "rosa/behavior/SkillHosting.h"

#include <rosa/behavior/detail/GatewaySkillAdapters.h>
#include <rosa/behavior/detail/SkillHostGatewayFactory.h>
#include <rosa/behavior/detail/SkillHostRuntime.h>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace rosa::behavior {
namespace {
::std::mutex& instanceMutex() {
    static ::std::mutex mutex;
    return mutex;
}

::std::shared_ptr<SkillHosting>& instanceSlot() {
    static ::std::shared_ptr<SkillHosting> slot;
    return slot;
}

bool sameKey(const SkillRef& left, const SkillRef& right) {
    return left.packageId == right.packageId && left.skillId == right.skillId && left.version == right.version;
}
} // namespace

struct SkillHosting::HostedSkills {
    ::std::shared_ptr<detail::SkillHostGateway> gateway;
    ::std::shared_ptr<detail::GatewaySkillRegistrationClient> registration;
    ::std::shared_ptr<detail::GatewaySkillExecutionReporter> reporter;
    ::std::shared_ptr<detail::GatewayChildSkillClient> child;
    ::std::unique_ptr<SkillHostRuntime> runtime;
    ::std::vector<SkillRef> keys;
};

SkillHosting::SkillHosting(::std::shared_ptr<::rosa::context::AppContext> context) : context_(::std::move(context)) {
}

SkillHosting::~SkillHosting() {
    ::std::unique_ptr<HostedSkills> owned;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        owned = ::std::move(hosted_);
    }
    if (owned) {
        try {
            static_cast<void>(owned->runtime->stop().get());
        } catch (...) {
        }
    }
}

::std::shared_ptr<SkillHosting> SkillHosting::getInstance() {
    auto context = ::rosa::context::AppContext::getInstance();
    ::std::lock_guard<::std::mutex> lock(instanceMutex());
    auto hosting = instanceSlot();
    if (!hosting || hosting->context_ != context) {
        hosting = ::std::shared_ptr<SkillHosting>(new SkillHosting(::std::move(context)));
        instanceSlot() = hosting;
    }
    return hosting;
}

void SkillHosting::registerSkills(::std::vector<detail::SharedSkillFactoryRegistration> registrations) {
    if (registrations.empty())
        throw ::std::invalid_argument("at least one Skill is required");
    const auto packageId = registrations.front().key.packageId;
    if (packageId.empty())
        throw ::std::invalid_argument("Skill package id is required");
    ::std::vector<SkillRef> keys;
    keys.reserve(registrations.size());
    for (const auto& registration : registrations) {
        if (registration.key.packageId != packageId)
            throw ::std::invalid_argument("Skills in one registration must share a package id");
        if (::std::find_if(keys.begin(), keys.end(),
                           [&](const SkillRef& key) { return sameKey(key, registration.key); }) != keys.end())
            throw ::std::invalid_argument("duplicate Skill key");
        keys.push_back(registration.key);
    }
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (busy_ || hosted_)
            throw ::std::logic_error("this process already hosts Skills");
        busy_ = true;
    }
    auto owned = ::std::make_unique<HostedSkills>();
    try {
        owned->gateway = context_->getSystemService<detail::SkillHostGateway>();
        owned->registration = ::std::make_shared<detail::GatewaySkillRegistrationClient>(*owned->gateway);
        owned->reporter = ::std::make_shared<detail::GatewaySkillExecutionReporter>(*owned->gateway);
        owned->child = ::std::make_shared<detail::GatewayChildSkillClient>(*owned->gateway);
        owned->runtime = ::std::make_unique<SkillHostRuntime>(packageId, owned->registration, owned->reporter,
                                                              owned->child, SkillHostRuntime::ContextDecorator{},
                                                              SkillHostRuntime::TerminalReleaseCallback{});
        if (!owned->runtime->registerSharedSkills(::std::move(registrations)))
            throw ::std::runtime_error("Skill factory registration failed");
        if (!owned->runtime->start().get())
            throw ::std::runtime_error("SkillHostGateway rejected the Host registration");
        owned->keys = ::std::move(keys);
        ::std::lock_guard<::std::mutex> lock(mutex_);
        hosted_ = ::std::move(owned);
        busy_ = false;
    } catch (...) {
        if (owned && owned->runtime && owned->runtime->running()) {
            try {
                static_cast<void>(owned->runtime->stop().get());
            } catch (...) {
            }
        }
        ::std::lock_guard<::std::mutex> lock(mutex_);
        busy_ = false;
        throw;
    }
}

void SkillHosting::unregisterSkills(const ::std::vector<SkillRef>& keys) {
    if (keys.empty())
        throw ::std::invalid_argument("at least one Skill identity is required");
    ::std::unique_ptr<HostedSkills> owned;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (busy_ || !hosted_ || keys.size() != hosted_->keys.size())
            throw ::std::invalid_argument("Skill identities do not match the hosted package");
        for (const auto& key : keys) {
            if (::std::find_if(hosted_->keys.begin(), hosted_->keys.end(), [&](const SkillRef& registered) {
                    return sameKey(key, registered);
                }) == hosted_->keys.end())
                throw ::std::invalid_argument("Skill identities do not match the hosted package");
        }
        for (::std::size_t i = 0; i < keys.size(); ++i) {
            if (::std::find_if(keys.begin(), keys.begin() + i,
                               [&](const SkillRef& earlier) { return sameKey(earlier, keys[i]); }) != keys.begin() + i)
                throw ::std::invalid_argument("duplicate Skill key");
        }
        busy_ = true;
        owned = ::std::move(hosted_);
    }
    try {
        const auto stopped = owned->runtime->stop().get();
        if (!stopped)
            throw ::std::runtime_error("SkillHostGateway Host unregistration failed");
        const auto unregistered = owned->runtime->unregisterSkills(keys);
        if (!unregistered)
            throw ::std::runtime_error("Skill unregistration failed");
        ::std::lock_guard<::std::mutex> lock(mutex_);
        busy_ = false;
    } catch (...) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        busy_ = false;
        if (owned)
            hosted_ = ::std::move(owned);
        throw;
    }
}

} // namespace rosa::behavior
