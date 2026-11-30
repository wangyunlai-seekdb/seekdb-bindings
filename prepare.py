import re
import subprocess
import sys
from pathlib import Path

source, revision, output = sys.argv[1:]


def read(path):
    return subprocess.check_output(
        ["git", "-C", source, "show", revision + ":" + path], text=True
    )


utility = read("src/oblib/lib/utility/ob_common_utility.cpp")
start = utility.index("\n#if !defined(__EMSCRIPTEN__) && (defined(__linux__)")
end = utility.index("\nint get_stackattr(", start)
stack_code = utility[start:end]
assert stack_code.count("int check_startup_stack(") == 1
assert stack_code.count("static int get_native_stackattr(") == 1

constants = read("src/oblib/lib/ob_errno.h")
codes = [
    re.search(r"^constexpr int " + symbol + r" = -?\d+;", constants, re.M)[0]
    for symbol in ("OB_SUCCESS", "OB_ERROR", "OB_NOT_SUPPORTED", "OB_ERR_SYS")
]
macro_source = read("src/oblib/lib/utility/ob_macro_utils.h")
macros = [
    re.search(r"^#define " + name + r"\([^\n]+", macro_source, re.M)[0]
    for name in ("OB_SUCC", "OB_FAIL")
]
Path(output).write_text(
    '#include "startup_probe.h"\n'
    + "\n".join(macros)
    + "\nnamespace oceanbase::common {\n"
    + "\n".join(codes)
    + "\n#define pthread_create probe_pthread_create\n"
    + stack_code
    + "\n#undef pthread_create\n"
    + '}\n#include "probe_main.inc"\n',
    encoding="utf-8",
)
print(subprocess.check_output(
    ["git", "-C", source, "rev-parse", revision], text=True
).strip())
