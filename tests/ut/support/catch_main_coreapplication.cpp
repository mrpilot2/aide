#define CATCH_CONFIG_RUNNER
#include <catch2/catch_session.hpp>

int main(int argc, char* argv[])
{
    // Deliberately no QCoreApplication and no QT_QPA_PLATFORM: the
    // [CoreApplication] tests construct aide::CoreApplication themselves, and
    // it must not need a display.
    return Catch::Session().run(argc, argv);
}
