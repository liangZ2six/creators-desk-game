#!/bin/sh
# 每台电脑克隆项目后跑一次：启用提交前检查，并检查 GitHub 相关环境。
# 只做检查和启用钩子，不安装任何东西、不读取任何密钥内容。
ok=0

if git config core.hooksPath .githooks; then
  echo "✓ 已启用提交前检查（.githooks）"
else
  echo "✗ 无法写入 Git 配置，请手动运行：git config core.hooksPath .githooks"
  ok=1
fi

if ! command -v gh >/dev/null 2>&1; then
  echo "✗ 没有安装 gh：见飞书《新电脑配置》或 https://cli.github.com"
  ok=1
elif gh auth status >/dev/null 2>&1; then
  echo "✓ gh 已登录：$(gh api user --jq .login 2>/dev/null)"
else
  echo "✗ gh 未登录：运行 gh auth login，选 GitHub.com → SSH → 浏览器登录"
  ok=1
fi

if ssh -T -o BatchMode=yes -o ConnectTimeout=8 git@github.com 2>&1 | grep -q "successfully authenticated"; then
  echo "✓ SSH 可以连接 GitHub"
else
  echo "✗ SSH 连不上 GitHub：检查 ~/.ssh/config 是否指定了 GitHub 钥匙（见 docs/github-flow.md 第 1 节）"
  ok=1
fi

email=$(git config user.email || true)
case "$email" in
  *@users.noreply.github.com) echo "✓ 提交邮箱使用 GitHub 隐私邮箱" ;;
  "") echo "✗ 没有设置提交邮箱：git config --global user.email <GitHub 隐私邮箱>"; ok=1 ;;
  *) echo "! 提交邮箱不是 GitHub 隐私邮箱，开源后会公开显示" ;;
esac

exit $ok
