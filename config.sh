
#!/usr/bin/env bash
# Ubuntu config for github actions CI/CD pipeline

set -euo pipefail

# ==========================================
# Configuration
# ==========================================

TARGET="x86_64-elf"
PREFIX="$HOME/opt/cross"

BINUTILS_VERSION="2.43.1"
GCC_VERSION="14.2.0"

JOBS="$(nproc)"

export PATH="$PREFIX/bin:$PATH"

echo "=========================================="
echo " LumaOS Build Environment Setup"
echo "=========================================="

# ==========================================
# Install Dependencies
# ==========================================

echo "[1/5] Installing dependencies..."

sudo apt-get update

sudo apt-get install -y \
    build-essential \
    gcc \
    g++ \
    make \
    binutils \
    nasm \
    jq \
    doxygen \
    graphviz \
    bison \
    flex \
    libgmp3-dev \
    libmpc-dev \
    libmpfr-dev \
    texinfo \
    wget \
    curl \
    xz-utils \
    ca-certificates \
    xorriso

# ==========================================
# Prepare Build Environment
# ==========================================

echo "[2/5] Preparing build environment..."

mkdir -p "$HOME/cross"
mkdir -p "$PREFIX"

cd "$HOME/cross"

# ==========================================
# Build Binutils
# ==========================================

echo "[3/5] Building Binutils..."

if ! command -v "$PREFIX/bin/${TARGET}-objcopy" &>/dev/null; then

    wget -q \
        "https://ftp.gnu.org/gnu/binutils/binutils-${BINUTILS_VERSION}.tar.xz"

    tar -xf "binutils-${BINUTILS_VERSION}.tar.xz"

    cd "binutils-${BINUTILS_VERSION}"

    mkdir build
    cd build

    ../configure \
        --target="$TARGET" \
        --prefix="$PREFIX" \
        --with-sysroot \
        --disable-nls \
        --disable-werror

    make -j"$JOBS"
    make install

    cd "$HOME/cross"

else
    echo "Binutils already installed. Skipping."
fi

# ==========================================
# Build GCC
# ==========================================

echo "[4/5] Building GCC..."

if ! command -v "$PREFIX/bin/${TARGET}-gcc" &>/dev/null; then

    wget -q \
        "https://ftp.gnu.org/gnu/gcc/gcc-${GCC_VERSION}/gcc-${GCC_VERSION}.tar.xz"

    tar -xf "gcc-${GCC_VERSION}.tar.xz"

    cd "gcc-${GCC_VERSION}"

    mkdir build
    cd build

    ../configure \
        --target="$TARGET" \
        --prefix="$PREFIX" \
        --disable-nls \
        --enable-languages=c \
        --without-headers \
        --disable-hosted-libstdcxx \
        --disable-multilib

    make -j"$JOBS" all-gcc
    make install-gcc

    cd "$HOME/cross"

else
    echo "GCC already installed. Skipping."
fi

# ==========================================
# Configure GitHub Actions PATH
# ==========================================

echo "[5/5] Configuring PATH..."

if [[ -n "${GITHUB_PATH:-}" ]]; then
    echo "$PREFIX/bin" >> "$GITHUB_PATH"
fi

export PATH="$PREFIX/bin:$PATH"

# ==========================================
# Verify Installation
# ==========================================

echo ""
echo "=========================================="
echo " Verifying Installed Tools"
echo "=========================================="

for tool in \
    "${TARGET}-gcc" \
    "${TARGET}-objcopy" \
    "${TARGET}-ld" \
    "${TARGET}-as" \
    "${TARGET}-objdump" \
    "${TARGET}-nm" \
    make \
    nasm \
    jq \
    doxygen
do
    if command -v "$tool" &>/dev/null; then
        echo "[OK] $tool"
    else
        echo "[ERROR] $tool not found!"
        exit 1
    fi
done

echo ""
echo "=========================================="
echo " Build Environment Ready!"
echo "=========================================="
