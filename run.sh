#!/usr/bin/env bash
# Build hx-core and run its tests/benchmarks.
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" &>/dev/null && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

usage() {
  cat <<EOF
Usage: $(basename "$0") [flags]

Builds the project, then runs the selected binaries (in this order):
  --spsc-test     run test_spsc      (SpscRing correctness test)
  --pool-test     run test_object_pool (ObjectPool correctness test)
  --spsc-bench    run bench_spsc     (SpscRing benchmark)
  --pool-bench    run bench_pool     (ObjectPool benchmark)
  --tests         run all tests   (--spsc-test --pool-test)
  --bench         run all benchmarks (--spsc-bench --pool-bench)
  --all           run everything (default if no flags given)
  --no-build      skip the cmake configure/build step
  -h, --help      show this help and exit
EOF
}

run_spsc_test=0
run_pool_test=0
run_spsc_bench=0
run_pool_bench=0
do_build=1

if [[ $# -eq 0 ]]; then
  run_spsc_test=1
  run_pool_test=1
  run_spsc_bench=1
  run_pool_bench=1
fi

while [[ $# -gt 0 ]]; do
  case "$1" in
    --spsc-test) run_spsc_test=1 ;;
    --pool-test) run_pool_test=1 ;;
    --spsc-bench) run_spsc_bench=1 ;;
    --pool-bench) run_pool_bench=1 ;;
    --tests) run_spsc_test=1; run_pool_test=1 ;;
    --bench) run_spsc_bench=1; run_pool_bench=1 ;;
    --all)
      run_spsc_test=1
      run_pool_test=1
      run_spsc_bench=1
      run_pool_bench=1
      ;;
    --no-build) do_build=0 ;;
    -h|--help) usage; exit 0 ;;
    *)
      echo "Unknown flag: $1" >&2
      usage >&2
      exit 1
      ;;
  esac
  shift
done

if [[ $do_build -eq 1 ]]; then
  cmake -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
  cmake --build "$BUILD_DIR" -j"$(nproc)"
fi

if [[ $run_spsc_test -eq 1 ]]; then
  echo "== test_spsc =="
  "${BUILD_DIR}/test_spsc"
  echo
fi

if [[ $run_pool_test -eq 1 ]]; then
  echo "== test_object_pool =="
  "${BUILD_DIR}/test_object_pool"
  echo
fi

if [[ $run_spsc_bench -eq 1 ]]; then
  echo "== bench_spsc =="
  "${BUILD_DIR}/bench_spsc"
  echo
fi

if [[ $run_pool_bench -eq 1 ]]; then
  echo "== bench_pool =="
  "${BUILD_DIR}/bench_pool"
  echo
fi
