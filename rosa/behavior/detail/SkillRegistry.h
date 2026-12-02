// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>

#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <vector>

#include "rosa/behavior/SkillTypes.h"

namespace rosa::behavior::detail {

enum class RegisterSkillsError;
enum class ResumeSkillHostSessionError;
enum class UnregisterSkillsError;
/**
 * Control-plane registry through which skill host processes provide skills.
 *
 * @par Remarks
 * Each host process belongs to one skill package and holds one session. Different skills of a
 * package may be provided by different hosts, and a skill may be provided by several hosts.
 * Implicit transport binding associates the session with the caller's @ref SkillHost and
 * @ref SkillExecutionGateway channels. When a session loses its transport, its skills
 * immediately become unavailable for new executions, while executions bound to it survive a
 * reconnection grace period and then fail with the system failure reason @ref
 * SkillSystemFailureReason::SkillHostUnavailable.
 */
class SkillRegistry {
   protected:
    SkillRegistry() = default;

   public:
    SkillRegistry(const SkillRegistry&) = delete;
    SkillRegistry& operator=(const SkillRegistry&) = delete;
    SkillRegistry(SkillRegistry&&) = delete;
    SkillRegistry& operator=(SkillRegistry&&) = delete;
    virtual ~SkillRegistry() = default;

    /**
     * Registers one host and the skills it can execute.
     *
     * @par Remarks
     * Package identity is supplied explicitly by the caller and must be authenticated by the registry.
     * Registration is atomic; when any metadata is rejected no skill
     * is registered.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param skills Metadata of every skill the host can execute.
     * @return Identifier of the opened session.
     * @throws @ref RegisterSkillsError::SkillsAlreadyRegistered The host process already holds a
     * session.
     * @throws @ref RegisterSkillsError::DuplicateSkillMetadata Two entries share the same skill ID
     * and version.
     * @throws @ref RegisterSkillsError::InvalidSkillSchema A declared schema is not a valid JSON
     * schema.
     * @throws @ref RegisterSkillsError::InvalidMaximumInstances A maximum instance count is zero.
     * @throws @ref RegisterSkillsError::ConflictingSkillMetadata Another host already registered
     * the same skill version with different metadata.
     */
    virtual ::async::task<::tl::expected<::std::string, ::rosa::Failure<RegisterSkillsError, ::rosa::TransportError>>>
    registerSkills(::std::vector<::rosa::behavior::QualifiedSkillMetadata> skills) = 0;
    /**
     * Rebinds an existing session to a replacement transport capability for the same process.
     *
     * @par Remarks
     * A successful resume increments the session generation and fences the previous generation of
     * that session. Executions bound to the session continue unchanged. A new process instance
     * cannot resume the session of a previous one.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Identifier of the session to resume.
     * @return Identifier of the resumed session, which stays the same.
     * @throws @ref ResumeSkillHostSessionError::SkillHostSessionNotFound The session is unknown or
     * its grace period has expired.
     * @throws @ref ResumeSkillHostSessionError::SkillHostSessionAlreadyActive The session is
     * still bound to a live transport.
     * @throws @ref ResumeSkillHostSessionError::InvalidControlPlaneEpoch The session belongs to a
     * previous control-plane epoch.
     */
    virtual ::async::task<
        ::tl::expected<::std::string, ::rosa::Failure<ResumeSkillHostSessionError, ::rosa::TransportError>>>
    resumeSession(::rosa::behavior::SkillHostSessionId sessionId) = 0;
    /**
     * Unregisters a host and ends its session.
     *
     * @par Remarks
     * In-flight executions bound to the session fail immediately with the system failure reason
     * @ref SkillSystemFailureReason::SkillPackageUnavailable, without a reconnection grace period.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Identifier of the session to end.
     * @throws @ref UnregisterSkillsError::SkillHostSessionNotFound The session is unknown.
     * @throws @ref UnregisterSkillsError::InvalidControlPlaneEpoch The session belongs to a
     * previous control-plane epoch.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<UnregisterSkillsError, ::rosa::TransportError>>>
    unregisterSkills(::rosa::behavior::SkillHostSessionId sessionId) = 0;
};

/**
 * Errors of @ref SkillRegistry::registerSkills.
 */
enum class RegisterSkillsError {
    kSkillsAlreadyRegistered = 0,
    kDuplicateSkillMetadata = 1,
    kInvalidSkillSchema = 2,
    kInvalidMaximumInstances = 3,
    kConflictingSkillMetadata = 4,
    kInvalidSkillMetadata = 5,
};

inline constexpr ::std::string_view toString(RegisterSkillsError value) noexcept {
    switch (value) {
    case RegisterSkillsError::kSkillsAlreadyRegistered:
        return "SkillsAlreadyRegistered";
    case RegisterSkillsError::kDuplicateSkillMetadata:
        return "DuplicateSkillMetadata";
    case RegisterSkillsError::kInvalidSkillSchema:
        return "InvalidSkillSchema";
    case RegisterSkillsError::kInvalidMaximumInstances:
        return "InvalidMaximumInstances";
    case RegisterSkillsError::kConflictingSkillMetadata:
        return "ConflictingSkillMetadata";
    case RegisterSkillsError::kInvalidSkillMetadata:
        return "InvalidSkillMetadata";
    }
    return {};
}

/**
 * Errors of @ref SkillRegistry::resumeSession.
 */
enum class ResumeSkillHostSessionError {
    kSkillHostSessionNotFound = 0,
    kSkillHostSessionAlreadyActive = 1,
    kInvalidControlPlaneEpoch = 2,
};

inline constexpr ::std::string_view toString(ResumeSkillHostSessionError value) noexcept {
    switch (value) {
    case ResumeSkillHostSessionError::kSkillHostSessionNotFound:
        return "SkillHostSessionNotFound";
    case ResumeSkillHostSessionError::kSkillHostSessionAlreadyActive:
        return "SkillHostSessionAlreadyActive";
    case ResumeSkillHostSessionError::kInvalidControlPlaneEpoch:
        return "InvalidControlPlaneEpoch";
    }
    return {};
}

/**
 * Errors of @ref SkillRegistry::unregisterSkills.
 */
enum class UnregisterSkillsError {
    kSkillHostSessionNotFound = 0,
    kInvalidControlPlaneEpoch = 1,
};

inline constexpr ::std::string_view toString(UnregisterSkillsError value) noexcept {
    switch (value) {
    case UnregisterSkillsError::kSkillHostSessionNotFound:
        return "SkillHostSessionNotFound";
    case UnregisterSkillsError::kInvalidControlPlaneEpoch:
        return "InvalidControlPlaneEpoch";
    }
    return {};
}

} // namespace rosa::behavior::detail
