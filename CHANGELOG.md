# Changelog

## [0.1.0-alpha.1]

### Added

- Add top-level CMake build and installed `rosa` package config: target `rosa`/`rosa::rosa`, C++17, `find_package(rosa CONFIG)`, `ROSA_INSTALL`, and links to `Async++`, `BehaviorTree.CPP`, `gRPC`, `protobuf`, `Threads`, `tl-expected`/`tl-optional`, `nlohmann_json`, `Microsoft GSL` and `iceoryx2-cxx` (`tomlplusplus` private).
- Add core process runtime and shared value types: `rosa::init` with required `packageId`, registry config from `/etc/robot/rosa/registry.toml` or `ROSA_REGISTRY_CONFIG`, `spin`/`shutdown`, typed `Failure`/`Issue` errors, `Empty` and validated `DateTime`.
- Add reactive data model and gRPC client transport internals: `EventEmitter`, `EventStream`, `StateCell`, `StateView`, move-only `Subscription` with cancellation and callback quiescence, remote state/event sources and shared gRPC client transport.
- Add Context service-hosting/discovery and service-registry contracts: `Context` registration, system service/entity lookup and discovery; `ServiceRegistrar`/`ServiceResolver`/`ServiceDescriptor`/`ServiceKey`; registration requires a configured `packageId`.
- Add hardware module for `Camera`, `Chassis`, `ImuSensor`, `JointControl` and `Lidar2DSensor` over gRPC or `iceoryx2` direct transport, with `hardware.proto` contracts and generated stubs.
- Add behavior module with the `Skill` programming model and workflow/scheduler control plane: `SkillContext`, `AppContext`/`SkillFactory` registration, `WorkflowScheduler`/`WorkflowStore`, `behavior.proto`/`system.proto` contracts and generated stubs.
- Add geometry module with REP-103 spatial types, `GeometryCodec`, direct-transport helper and `geometry.proto` contract with generated stubs.
- Add generic direct transport primitives on `iceoryx2` shared memory: FIFO pub/sub with lifetime-managed samples, `Writer`/`Reader`/`Listener`/`Lease`, and in-place `Values` types.
