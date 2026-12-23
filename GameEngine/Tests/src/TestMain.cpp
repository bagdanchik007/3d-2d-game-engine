#include "Engine/Core/Log.h"

#include <catch2/catch_session.hpp>

int main(int argc, char* argv[])
{
    Engine::Log::Init();
    return Catch::Session().run(argc, argv);
}
