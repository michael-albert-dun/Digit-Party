# Sourced by every run_*.sh in experiments/*/ (after the script has cd'ed into its own folder).
#   source ../common.sh
# Gives you:  DP_ROOT, DP_PARAMS (exported: where the C++ programs find the tuned parameters p1.txt), dp_build,
# and makes sure bin/ (compiled programs) and results/ (all output data) exist in the experiment folder.
DP_ROOT=$(cd ../.. && pwd)
export DP_PARAMS="$DP_ROOT/params/p1.txt"
DP_SRC="$DP_ROOT/src"
SDK=$(xcrun --show-sdk-path 2>/dev/null)
DP_EXTRA=""; [ -n "$SDK" ] && DP_EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"   # Mac: the Command Line Tools lack libc++ headers; use the SDK's
mkdir -p bin results
# dp_build NAME SOURCE [extra compiler flags]   -> bin/NAME, rebuilt only when SOURCE is newer.  Override the compiler with CXX=g++.
dp_build() {
  local name=$1 src=$2; shift 2
  if [ ! -x "bin/$name" ] || [ "$src" -nt "bin/$name" ]; then
    echo "compiling $src ..."
    ${CXX:-clang++} -std=c++17 -O3 $DP_EXTRA -I"$DP_SRC" "$@" -o "bin/$name" "$src" || { echo "compile failed"; exit 1; }
  fi
}
