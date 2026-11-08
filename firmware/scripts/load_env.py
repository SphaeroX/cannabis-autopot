# PlatformIO pre-build hook: passes optional bench defaults from the repo-root .env to the
# firmware as AUTOPOT_<NAME> preprocessor defines. Without .env (or with empty values) the
# build works unchanged. Only variable NAMES are ever printed, never values.
#
# Known variables are listed in .env.example; add every new one there and here.

import os

Import("env")  # noqa: F821  (provided by PlatformIO/SCons)

KNOWN_KEYS = (
    "WIFI_SSID",
    "WIFI_PASSWORD",
    "TELEGRAM_BOT_TOKEN",
    "TELEGRAM_CHAT_ID",
    "PROV_POP",
)


def parse_env_file(path):
    values = {}
    with open(path, encoding="utf-8") as handle:
        for raw in handle:
            line = raw.strip()
            if not line or line.startswith("#") or "=" not in line:
                continue
            key, value = line.split("=", 1)
            key = key.strip()
            value = value.strip()
            if len(value) >= 2 and value[0] == value[-1] and value[0] in "\"'":
                value = value[1:-1]
            values[key] = value
    return values


env_path = os.path.join(env.subst("$PROJECT_DIR"), "..", ".env")  # noqa: F821
if os.path.isfile(env_path):
    values = parse_env_file(env_path)
    used = [key for key in KNOWN_KEYS if values.get(key)]
    for key in used:
        env.Append(CPPDEFINES=[("AUTOPOT_" + key, env.StringifyMacro(values[key]))])  # noqa: F821
    print("load_env: bench defaults from .env: " + (", ".join(used) if used else "none"))
else:
    print("load_env: no .env, building without bench defaults")
