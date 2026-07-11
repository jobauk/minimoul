#!/bin/sh
set -e

APP_NAME="minimoul"
TMP_DIR="$(mktemp -d)"

trap "rm -rf $TMP_DIR" EXIT

git clone --depth=1 "https://github.com/jobauk/minimoul.git" "$TMP_DIR" > /dev/null 2>&1

rm -f "$HOME/.local/bin/$APP_NAME"
cc -Wall -Wextra -Werror -DDATA_DIR=\""$HOME"/.local/share/"$APP_NAME"\" "$TMP_DIR/minimoul/main.c" "$TMP_DIR/minimoul/strutil.c" "$TMP_DIR/lib/process.c" -I"$TMP_DIR/lib" -o "$HOME/.local/bin/$APP_NAME"

rm -rf "$HOME/.local/share/$APP_NAME"
mkdir "$HOME/.local/share/$APP_NAME"
mkdir "$HOME/.local/share/$APP_NAME/src"
mkdir "$HOME/.local/share/$APP_NAME/include"

cp "$TMP_DIR"/{test_runner,lib}/*.c "$HOME/.local/share/$APP_NAME/src/"
cp "$TMP_DIR"/{test_runner,lib}/*.h "$HOME/.local/share/$APP_NAME/include/"
cp -r "$TMP_DIR/tests" "$HOME/.local/share/$APP_NAME/"

ls -la $TMP_DIR/*
