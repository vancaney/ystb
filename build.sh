#!/bin/bash

set -euo pipefail

CC="${CC:-cc}"
CFLAGS=(-std=c11 -Wall -Wextra -Wshadow -Iinclude)
COMMON_FLAGS=(-include stdint.h)

# y_doubly_linked_list.c uses the platform-specific qsort_r signature.
if [[ "$(uname -s)" == "Darwin" ]]; then
    PLATFORM_FLAGS=(-D_DARWIN_C_SOURCE)
else
    PLATFORM_FLAGS=(-D_GNU_SOURCE)
fi

SOURCES=(source/*.c)

build_main() {
    "$CC" "${CFLAGS[@]}" "${COMMON_FLAGS[@]}" "${PLATFORM_FLAGS[@]}" \
        main.c "${SOURCES[@]}" -o main
}

build_tests() {
    mkdir -p tests/bin
    "$CC" "${CFLAGS[@]}" "${COMMON_FLAGS[@]}" "${PLATFORM_FLAGS[@]}" \
        tests/test_all.c "${SOURCES[@]}" -o tests/bin/test_all
}

build_sanitize() {
    mkdir -p tests/bin
    "$CC" "${CFLAGS[@]}" "${COMMON_FLAGS[@]}" "${PLATFORM_FLAGS[@]}" \
        -fsanitize=address,undefined \
        -fno-omit-frame-pointer \
        -g \
        tests/test_all.c "${SOURCES[@]}" -o tests/bin/test_sanitize
}

clean() {
    rm -f main
    rm -rf tests/bin
}

case "${1:-build}" in
    build)
        build_main
        ;;
    test)
        build_tests
        ./tests/bin/test_all
        ;;
    sanitize)
        build_sanitize
        ./tests/bin/test_sanitize
        ;;
    clean)
        clean
        ;;
    rebuild)
        clean
        build_main
        ;;
    help|-h|--help)
        cat <<'EOF'
Usage:
  ./build.sh              Build main
  ./build.sh build        Build main
  ./build.sh test         Build and run the test suite
  ./build.sh sanitize     Build and run tests with ASan + UBSan
  ./build.sh clean        Remove build artifacts
  ./build.sh rebuild      Clean and rebuild main
EOF
        ;;
    *)
        echo "Unknown command: $1"
        echo "Run './build.sh help' for usage."
        exit 1
        ;;
esac
