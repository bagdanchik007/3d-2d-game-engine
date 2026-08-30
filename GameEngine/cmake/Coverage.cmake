# Applies GCC/Clang's --coverage flag (gcov-compatible instrumentation) to
# a given target - off by default (see ENGINE_ENABLE_COVERAGE in the root
# CMakeLists.txt) because coverage instrumentation measurably slows down
# both compilation and the instrumented binary's own execution; nobody
# building this project for normal development or the Sandbox demo should
# pay that cost just because the option exists.
#
# IMPORTANT: --coverage is not just a compile flag, it's also a LINK flag -
# it pulls in libgcov, the runtime providing __gcov_init/__gcov_exit/
# __gcov_merge_add. Any executable linking against an instrumented STATIC
# LIBRARY (Sandbox and EngineBenchmarks both link libEngine.a) needs
# --coverage on ITS OWN link step too, even though none of that
# executable's own source files are instrumented - omitting it produces
# undefined-reference linker errors for the gcov runtime symbols, not a
# silent "coverage just doesn't work" failure. This was found by actually
# attempting a coverage build end-to-end, not reasoned out in advance -
# every target below that links Engine calls this function for exactly
# that reason.
function(engine_enable_coverage target_name)
    if(NOT ENGINE_ENABLE_COVERAGE)
        return()
    endif()

    if(MSVC)
        message(WARNING "ENGINE_ENABLE_COVERAGE has no effect with MSVC - gcov-style --coverage is a GCC/Clang flag. Use MSVC's own /Bpackedcov or Visual Studio's built-in coverage tooling instead.")
        return()
    endif()

    target_compile_options(${target_name} PRIVATE --coverage -O0 -g)
    target_link_options(${target_name} PRIVATE --coverage)
endfunction()
