"""Create a new platformer game from the template.

    python tools/create-game.py MyGame

Generates:
  gamesrc/mygame/       code, from tools/gametemplate/
  assets/MyGame/        assets, from tools/assetstemplate/ (boot.lua)

In every template file name "Template" becomes the game name, and in every
text file ##GAMENAME## becomes the game name. The build picks up the new
gamesrc/ folder as a `mygame` executable on the next configure; there is
nothing to register.

Works from any directory: paths default to this script's location. Nothing is
written unless the whole game was generated; on any error the script exits
with status 1 and leaves the repo untouched.
"""

import argparse
import re
import shutil
import sys
import tempfile
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent
REPO_ROOT = TOOLS_DIR.parent

DEFAULT_CODE_TEMPLATE = TOOLS_DIR / "gametemplate"
DEFAULT_ASSETS_TEMPLATE = TOOLS_DIR / "assetstemplate"
DEFAULT_CODE_DEST = REPO_ROOT / "gamesrc"
DEFAULT_ASSETS_DEST = REPO_ROOT / "assets"

NAME_PLACEHOLDER = "##GAMENAME##"
FILE_NAME_PLACEHOLDER = "Template"

# The name becomes a C++ namespace and class-name prefix (namespace MyGame,
# MyGameApp, ...), so it must be a plain identifier. Leading underscores are
# rejected too: _Upper and __x identifiers are reserved in C++.
NAME_PATTERN = re.compile(r"^[A-Za-z][A-Za-z0-9_]*$")

CPP_KEYWORDS = {
    "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor",
    "bool", "break", "case", "catch", "char", "char8_t", "char16_t",
    "char32_t", "class", "compl", "concept", "const", "consteval",
    "constexpr", "constinit", "const_cast", "continue", "co_await",
    "co_return", "co_yield", "decltype", "default", "delete", "do", "double",
    "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false",
    "float", "for", "friend", "goto", "if", "inline", "int", "long",
    "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr",
    "operator", "or", "or_eq", "private", "protected", "public", "register",
    "reinterpret_cast", "requires", "return", "short", "signed", "sizeof",
    "static", "static_assert", "static_cast", "struct", "switch", "template",
    "this", "thread_local", "throw", "true", "try", "typedef", "typeid",
    "typename", "union", "unsigned", "using", "virtual", "void", "volatile",
    "wchar_t", "while", "xor", "xor_eq",
}

# Namespaces of the engine and its libraries. A game namespace with the same
# name would silently merge into theirs.
RESERVED_NAMESPACES = {
    "aether", "secs", "hadron", "rztl", "rzml", "nether", "std", "glm",
    "Tmx", "tinyxml2", "json11", "fmt", "ImGui", "inipp", "tweeny",
}

# CMake targets that already exist in the build (engine, libraries, and the
# ones CMake/CTest/Visual Studio generate). The game's target is its
# lowercased name, so a clash is a configure error. Compared case-insensitively
# because Visual Studio project files live on a case-insensitive filesystem.
RESERVED_TARGETS = {
    "aether", "aether-qt", "aether_tests", "secs", "hadron", "tmxparser",
    "all", "all_build", "zero_check", "install", "run_tests", "package",
    "clean", "help", "test", "edit_cache", "rebuild_cache",
    "continuous", "experimental", "nightly", "nightlymemorycheck",
}

# Windows device names cannot be used as folder names.
WINDOWS_DEVICE_NAMES = {"con", "prn", "aux", "nul"} | {
    f"{port}{n}" for port in ("com", "lpt") for n in range(1, 10)
}


class GameCreationError(Exception):
    pass


def validate_name(name):
    if not NAME_PATTERN.match(name):
        raise GameCreationError(
            f"Invalid game name '{name}': it becomes a C++ namespace and class "
            "prefix, so use letters, digits and underscores, starting with a "
            "letter (e.g. MyGame).")

    lowered = name.lower()
    if name in CPP_KEYWORDS:
        raise GameCreationError(f"Invalid game name '{name}': it is a C++ keyword.")
    if lowered in {ns.lower() for ns in RESERVED_NAMESPACES}:
        raise GameCreationError(
            f"Invalid game name '{name}': it clashes with the '{name}' namespace "
            "of the engine or one of its libraries.")
    if lowered.startswith("aether_plugin_") or lowered in RESERVED_TARGETS:
        raise GameCreationError(
            f"Invalid game name '{name}': its build target '{lowered}' clashes "
            "with an existing CMake target.")
    if lowered in WINDOWS_DEVICE_NAMES:
        raise GameCreationError(
            f"Invalid game name '{name}': '{lowered}' is a reserved Windows device name.")


def render_tree(template_dir, out_dir, name):
    """Copy template_dir to out_dir, substituting the game name in file and
    folder names and in the contents of text files. Bytes are written back
    exactly, so line endings and encoding are preserved. Files that are not
    UTF-8 text (images, fonts, ...) are copied unchanged."""
    for src in sorted(template_dir.rglob("*")):
        if not src.is_file():
            continue

        relative = src.relative_to(template_dir)
        dst = out_dir.joinpath(*(part.replace(FILE_NAME_PLACEHOLDER, name) for part in relative.parts))
        dst.parent.mkdir(parents=True, exist_ok=True)

        data = src.read_bytes()
        try:
            text = data.decode("utf-8")
        except UnicodeDecodeError:
            dst.write_bytes(data)
            continue

        dst.write_bytes(text.replace(NAME_PLACEHOLDER, name).encode("utf-8"))


def require_template(path, what):
    if not path.is_dir():
        raise GameCreationError(f"{what} template folder '{path}' does not exist or is not a folder.")


def create_game(name, code_template, assets_template, code_dest, assets_dest):
    validate_name(name)
    require_template(code_template, "Code")
    require_template(assets_template, "Assets")

    game_dir = code_dest / name.lower()
    assets_dir = assets_dest / name

    if game_dir.exists():
        raise GameCreationError(f"Game folder '{game_dir}' already exists. Nothing was changed.")

    # Assets for this game may already exist (e.g. art made before the code).
    # They are never overwritten; the assets template is skipped instead.
    create_assets = not assets_dir.exists()

    # Render everything into a staging folder first and only move it into the
    # repo once it is complete, so a failure halfway never leaves a partial
    # game behind (which would also block a retry, since the folder would
    # already exist).
    with tempfile.TemporaryDirectory(prefix="create-game-") as staging:
        staging = Path(staging)
        code_stage = staging / "code"
        assets_stage = staging / "assets"

        render_tree(code_template, code_stage, name)
        if create_assets:
            render_tree(assets_template, assets_stage, name)

        code_dest.mkdir(parents=True, exist_ok=True)
        shutil.move(str(code_stage), str(game_dir))
        if create_assets:
            try:
                assets_dest.mkdir(parents=True, exist_ok=True)
                shutil.move(str(assets_stage), str(assets_dir))
            except Exception:
                shutil.rmtree(game_dir, ignore_errors=True)
                raise

    return game_dir, assets_dir, create_assets


def display(path):
    try:
        return path.resolve().relative_to(REPO_ROOT).as_posix()
    except ValueError:
        return str(path)


def main():
    parser = argparse.ArgumentParser(
        description="Create a new platformer game from the template.")
    parser.add_argument(
        "name",
        help="game name, a C++ identifier such as MyGame. Used as the namespace "
             "and class prefix; lowercased for the gamesrc/ folder and build target.")
    parser.add_argument("--src", type=Path, default=DEFAULT_CODE_TEMPLATE,
                        help=f"code template folder (default: {display(DEFAULT_CODE_TEMPLATE)})")
    parser.add_argument("--assets-src", type=Path, default=DEFAULT_ASSETS_TEMPLATE,
                        help=f"assets template folder (default: {display(DEFAULT_ASSETS_TEMPLATE)})")
    parser.add_argument("--dest", type=Path, default=DEFAULT_CODE_DEST,
                        help=f"folder that holds the games (default: {display(DEFAULT_CODE_DEST)})")
    parser.add_argument("--assets-dest", type=Path, default=DEFAULT_ASSETS_DEST,
                        help=f"folder that holds the game assets (default: {display(DEFAULT_ASSETS_DEST)})")
    args = parser.parse_args()

    try:
        game_dir, assets_dir, created_assets = create_game(
            args.name, args.src, args.assets_src, args.dest, args.assets_dest)
    except (GameCreationError, OSError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1

    print(f"Created game '{args.name}':")
    print(f"  code:   {display(game_dir)}")
    if created_assets:
        print(f"  assets: {display(assets_dir)}")
    else:
        print(f"  assets: {display(assets_dir)} already exists, left untouched "
              "(it needs a boot.lua with windowWidth, windowHeight and orthoScale)")
    print()
    print("Next: run ./cmake.ps1 (or ./cmake.sh) from the repo root. The "
          f"'{args.name.lower()}' executable is picked up automatically; run it from the repo root.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
