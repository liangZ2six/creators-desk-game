#!/bin/sh
# 验收用：在临时克隆里试着提交违规文件，确认提交前检查真的会拦。
# 不改动当前仓库；临时目录留在系统临时文件夹里，结束时打印路径。
set -e
repo=$(git rev-parse --show-toplevel)
tmp=$(mktemp -d)
git clone -q "$repo" "$tmp/clone"
cd "$tmp/clone"
git config core.hooksPath .githooks
git config user.email test@example.com
git config user.name test

fail=0
expect_block() {
  git add -f "$1"
  if git commit -qm test >/dev/null 2>&1; then
    echo "✗ 没拦住：$1"; fail=1
    git reset -q --soft HEAD~1
  else
    echo "✓ 已拦截：$1"
  fi
  git reset -q
}

echo x > a.sqlite;              expect_block a.sqlite
mkdir -p .dev-data; echo x > .dev-data/app.db; expect_block .dev-data/app.db
echo "KEY=1" > .env;            expect_block .env
echo "KEY=1" > .env.local;      expect_block .env.local
echo x > server.key;            expect_block server.key
dd if=/dev/zero of="大文件.bin" bs=1048576 count=6 2>/dev/null; expect_block "大文件.bin"

echo "KEY=" > .env.example
git add .env.example
if git commit -qm example >/dev/null 2>&1; then echo "✓ .env.example 可以提交"; else echo "✗ .env.example 被误拦"; fail=1; fi

echo "临时克隆在：$tmp/clone"
exit $fail
