#include <eazybuild.h>

#define PROJECT "hlinstaller"
#define VERSION "0.1.0"
#define CSTAND c11
#define OUT_DIR "build"
#define COMPILE_COMMANDS 1

EZ_TASK_DESC(build, "Build HL Installer")
{
    Target app = {
        .name = PROJECT,
        .kind = TARGET_EXE,
        .sources = EZ_ALLIN("src", ".c"),
        .includes = EZ_LIST("third-party"),
        .libs = EZ_LIST("SDL3_image", "SDL3_ttf", "SDL3", "fontconfig", "cjson", "utf8proc"),
        .flags = EZ_LIST("-Wall", "-Wextra"),
        .debug_flags = EZ_LIST("-O0", "-g"),
        .release_flags = EZ_LIST("-O2", "-DNDEBUG"),
    };
    return build_target(&app);
}

EZ_TASK_DESC(run, "Build and open HL Installer")
{
    int result = ez_run_task("build");
    if (result != 0) {
        return result;
    }
    return ez_exec_with_args(OUT_DIR "/" PROJECT);
}
