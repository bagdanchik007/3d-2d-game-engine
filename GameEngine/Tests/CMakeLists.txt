add_executable(EngineTests
    src/TestMain.cpp
    src/ProjectStoreTests.cpp
    src/TransformHistoryTests.cpp
    src/PickingTests.cpp
    src/CoreTests.cpp
    src/TimestepTests.cpp
    src/EventTests.cpp
    src/LayerStackTests.cpp
    src/ApplicationTests.cpp
    src/VecTests.cpp
    src/Mat4Tests.cpp
    src/QuaternionTests.cpp
    src/TransformComponentTests.cpp
    src/UUIDTests.cpp
    src/MeshLoadingTests.cpp
    src/AssetManagerTests.cpp
    src/ECS/EntityTests.cpp
    src/ECS/ComponentPoolTests.cpp
    src/ECS/RegistryTests.cpp
    src/ECS/ViewTests.cpp
    src/Physics/AABBTests.cpp
    src/Physics/RigidBodyTests.cpp
    src/Physics/PhysicsWorldTests.cpp
    src/Scene/SceneTests.cpp
    src/BehaviorScriptTests.cpp
    src/Scene/SceneSerializerTests.cpp
    src/ConsoleSinkTests.cpp
    src/ProfilerTests.cpp
    src/JobSystemTests.cpp
)

target_link_libraries(EngineTests
    PRIVATE
        Engine
        Catch2::Catch2
)

engine_set_warnings(EngineTests)

set_target_properties(EngineTests PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)

include(CTest)
include(Catch)
catch_discover_tests(EngineTests)
