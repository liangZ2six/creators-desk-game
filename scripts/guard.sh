#!/bin/sh
# 检查不能进 Git 的文件：数据库、密钥、超过 5MB 的文件。
# 用法：
#   sh scripts/guard.sh --staged   检查暂存区（提交前检查调用）
#   sh scripts/guard.sh            检查当前提交里的所有文件（CI 调用）
max=5242880

# 中文文件名默认会被 Git 转义成 "\345..."，关掉转义才能按原名检查
if [ "$1" = "--staged" ]; then
  list() { git -c core.quotePath=false diff --cached --name-only --diff-filter=AM; }
  fsize() { git cat-file -s ":$1"; }
else
  if ! git rev-parse -q --verify HEAD >/dev/null; then
    echo "guard: 还没有任何提交，跳过"
    exit 0
  fi
  list() { git -c core.quotePath=false ls-tree -r --name-only HEAD; }
  fsize() { git cat-file -s "HEAD:$1"; }
fi

list | while IFS= read -r f; do
  case "$f" in
    .env.example|*/.env.example) ;;
    .dev-data/*|*.sqlite|*.sqlite3|*.db|*-wal|*-shm|.env|.env.*|*/.env|*/.env.*|*.pem|*.key)
      echo "已拦截：$f 属于数据或密钥，不能提交" >&2
      exit 1 ;;
  esac
  # 读不到大小时直接拦下，不能默默放过
  if ! s=$(fsize "$f") || [ -z "$s" ]; then
    echo "已拦截：读不到 $f 的大小，请检查文件名" >&2
    exit 1
  fi
  if [ "$s" -gt "$max" ]; then
    echo "已拦截：$f 超过 5MB，成品请放 GitHub Release 或网盘" >&2
    exit 1
  fi
done || exit 1

echo "guard: 通过"
