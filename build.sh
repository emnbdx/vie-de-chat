#!/bin/sh
# Compile Vie de Chat. GBDK-2020 vient de $GBDK_HOME, de ./tools/gbdk,
# ou est téléchargé pour la plateforme courante.
set -e
cd "$(dirname "$0")"

GBDK_VERSION=4.6.0

if [ -n "$GBDK_HOME" ]; then
  if [ ! -x "$GBDK_HOME/bin/lcc" ]; then
    echo "GBDK_HOME=$GBDK_HOME ne contient pas bin/lcc" >&2
    exit 1
  fi
elif [ -x "$PWD/tools/gbdk/bin/lcc" ]; then
  GBDK_HOME="$PWD/tools/gbdk"
fi

if [ -z "$GBDK_HOME" ]; then
  os=$(uname -s)
  arch=$(uname -m)
  case "$os-$arch" in
    Darwin-arm64) asset=gbdk-macos-arm64.tar.gz ;;
    Darwin-x86_64) asset=gbdk-macos.tar.gz ;;
    Linux-aarch64|Linux-arm64) asset=gbdk-linux-arm64.tar.gz ;;
    Linux-x86_64) asset=gbdk-linux64.tar.gz ;;
    *)
      echo "Pas de binaire GBDK-2020 pour $os $arch." >&2
      echo "Installe GBDK puis exporte GBDK_HOME : https://github.com/gbdk-2020/gbdk-2020/releases" >&2
      exit 1
      ;;
  esac
  url="https://github.com/gbdk-2020/gbdk-2020/releases/download/${GBDK_VERSION}/${asset}"
  echo "Téléchargement de ${asset} (${GBDK_VERSION})..."
  mkdir -p tools
  tmp=$(mktemp -d)
  curl -fL --retry 3 -o "$tmp/gbdk.tar.gz" "$url"
  rm -rf tools/gbdk
  tar -xzf "$tmp/gbdk.tar.gz" -C tools
  rm -rf "$tmp"
  if [ "$os" = Darwin ]; then
    xattr -dr com.apple.quarantine tools/gbdk 2>/dev/null || true
  fi
  GBDK_HOME="$PWD/tools/gbdk"
fi

if [ ! -x "$GBDK_HOME/bin/lcc" ]; then
  echo "lcc introuvable dans $GBDK_HOME/bin" >&2
  exit 1
fi

"$GBDK_HOME/bin/lcc" -Dstatic= -Wm-yC -Wm-yt0x1B -Wm-yo2 -Wm-ya1 -Wm-yn"VIEDECHAT" -Wl-m -Wl-j -o viedechat.gbc main.c gfx.c
