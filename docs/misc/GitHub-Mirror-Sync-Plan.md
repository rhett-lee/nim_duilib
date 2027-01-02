# GitHub 仓库自动镜像同步方案（GitCode / Gitee）

## 背景

nim_duilib 的主仓库托管在 GitHub：`https://github.com/rhett-lee/nim_duilib.git`。

当前仓库情况：

- 长期分支：`main`、`develop`、`develop2`、`develop-cpp17`
- 标签：8 个
- 未使用 Git LFS，仓库体积约 200MB（pack）
- `main` 和 `develop` 已有 `.github/workflows/ci.yml`

目标：当 GitHub 仓库内容变化时，自动同步到 `gitcode.com` 和 `gitee.com` 上的镜像仓库。

## 一、方案选型

| 方案 | 实时性 | 处理分支/标签删除、强制推送 | 维护成本 | 结论 |
|---|---|---|---|---|
| **GitHub Actions 主动推送**（`git push --mirror` 到 GitCode/Gitee） | push 后秒级 | 完整支持 | 低（只在 GitHub 仓库存一份 workflow） | **推荐作为主方案** |
| Gitee/GitCode 平台自带的“仓库镜像” | 平台定时拉取，通常有延迟/次数限制，Gitee 多为手动同步 | 弱 | 低 | 仅作备用/兜底 |
| 自建服务器 cron 拉取推送 | 定时 | 完整 | 需要一台常开机器 | 不必要 |

**核心思路：GitHub 是唯一写入源（single source of truth），镜像仓库保持只读**。在 GitHub 仓库中放一个 GitHub Actions workflow，每当发生 `push`、分支或标签被删除（`delete`）、定时校准（`schedule`）或手动触发（`workflow_dispatch`）时，运行器先把仓库完整裸克隆下来，再把所有 refs 强制镜像推送到 GitCode 和 Gitee。

```
开发者 push / 删分支 / 打 tag
        │
        ▼
   GitHub 仓库 ──► GitHub Actions (mirror.yml)
        │                 │ git clone --bare
        │                 ▼
        │           git push --mirror
        │            ├──► gitcode.com/<user>/nim_duilib
        │            └──► gitee.com/<user>/nim_duilib
        └─ schedule 每天兜底一次（补齐漏触发/失败重试）
```

## 二、前置准备

1. **在 GitCode、Gitee 各建一个公开空仓库**，例如 `nim_duilib`，**不要勾选初始化 README/.gitignore/License**，保持完全空仓；也不要在镜像仓开启分支保护，否则强制推送会被拒绝。
2. **生成访问令牌**：
   - Gitee：设置 → 私人令牌，勾选 `projects`（仓库读写）。
   - GitCode：个人设置 → 访问令牌，勾选仓库读写权限。
3. **在 GitHub 仓库的 Settings → Secrets and variables → Actions 中添加 4 个 Secret**：
   - `GITEE_USERNAME` / `GITEE_TOKEN`
   - `GITCODE_USERNAME` / `GITCODE_TOKEN`
   - 用户名用账号的**用户名/命名空间**，不是邮箱或昵称；先在本机用 `git push https://用户名:令牌@gitee.com/...` 手动验证一次令牌是否可用。
4. 建议镜像仓库路径与 GitHub 保持同名、同默认分支，方便 README 里做互链。

## 三、Workflow 设计

在 GitHub 仓库 `main` 分支新增 `.github/workflows/mirror.yml`：

```yaml
name: Mirror to GitCode and Gitee

on:
  push:
    branches: ['**']
    tags: ['**']
  delete:
  schedule:
    - cron: '17 3 * * *'   # 每天 UTC 03:17（北京时间 11:17）兜底全量校准
  workflow_dispatch:

concurrency:
  group: repo-mirror
  cancel-in-progress: false

permissions:
  contents: read

jobs:
  mirror:
    runs-on: ubuntu-latest
    timeout-minutes: 30
    steps:
      - name: Bare clone from GitHub
        run: |
          set -euo pipefail
          git clone --bare "https://github.com/${GITHUB_REPOSITORY}.git" repo.git

      - name: Push to Gitee
        id: gitee
        continue-on-error: true
        env:
          USER: ${{ secrets.GITEE_USERNAME }}
          TOKEN: ${{ secrets.GITEE_TOKEN }}
        run: |
          set -euo pipefail
          cd repo.git
          git push --mirror "https://${USER}:${TOKEN}@gitee.com/<gitee用户名>/nim_duilib.git"

      - name: Push to GitCode
        id: gitcode
        continue-on-error: true
        env:
          USER: ${{ secrets.GITCODE_USERNAME }}
          TOKEN: ${{ secrets.GITCODE_TOKEN }}
        run: |
          set -euo pipefail
          cd repo.git
          git push --mirror "https://${USER}:${TOKEN}@gitcode.com/<gitcode用户名>/nim_duilib.git"

      - name: Check results
        if: always()
        run: |
          echo "Gitee:   ${{ steps.gitee.outcome }}"
          echo "GitCode: ${{ steps.gitcode.outcome }}"
          if [ "${{ steps.gitee.outcome }}" != "success" ] || [ "${{ steps.gitcode.outcome }}" != "success" ]; then
            exit 1
          fi
```

设计要点说明：

- **为什么用 `git clone --bare` + `git push --mirror`**：普通裸克隆只拉取 `refs/heads/*` 和 `refs/tags/*`，不会像 `git clone --mirror` 那样把 GitHub 的 `refs/pull/*` 也拉下来；随后推送的 `--mirror` 会把本地所有 refs 强制同步到目标，并**自动删除目标上多余的分支和标签**，因此天然支持强推、删除分支、删除 tag，不需要自己写删除逻辑。
- **为什么加 `schedule`**：GitHub Actions 不会触发分支刚创建但分支里还没有 workflow 文件时的 `push` 事件（workflow 文件必须存在于被推送的分支上）。目前 `main`、`develop` 有 workflow，`develop2`、`develop-cpp17` 合并后也能实时触发；新分支即使首推漏同步，最多一天内由定时任务补上，也可以随时用 `workflow_dispatch` 手动触发。
- **并发控制**：通过 `concurrency` 串行执行，避免两次 push 同时向镜像推送造成竞争；不取消进行中的任务，防止半同步状态。
- **失败隔离**：用 `continue-on-error` 让 Gitee 和 GitCode 其中一个失败时另一个仍继续同步，最后统一以非 0 退出，这样 Actions 页面能显示红色失败提示，便于发现；失败内容会在下一次 push 或定时校准时自动补齐，因为 `--mirror` 的同步是幂等的。
- **密钥安全**：token 通过 `env` 注入，并用 `${USER}:${TOKEN}` 引用；GitHub Actions 会自动在日志中脱敏 secrets，同时我们不开 `set -x`，避免令牌泄露。

## 四、需要注意的坑

1. **镜像仓默认分支**：空仓库被首次镜像推送后，平台默认分支可能仍停在 `master`，导致首页显示空或 404。推送完成后到 GitCode/Gitee 仓库设置里把默认分支改为 `main`（以后新建的镜像仓也要做一次）。
2. **平台限制**：Gitee 免费仓库有仓库容量上限（约 500MB）和单文件大小限制，当前 200MB 没问题；但后续如果引入大二进制依赖，可能触达上限，届时改用 `git lfs` 或改用可配置的外部托管。
3. **不要在镜像仓提交代码**：GitCode/Gitee 上的任何直接修改都会被下一次同步覆盖；如需收集社区 PR/MR，约定在 GitHub 提交，镜像仓只读。
4. **首次全量同步耗时**：首次会推送全量约 200MB 历史，可能花几分钟；后续增量只传新增对象，很快。
5. **GitHub Actions 额度**：公开仓库的 Actions 免费，每天一次兜底 + 每次 push 一次，成本可忽略。
6. **workflow 自身会被同步过去**：GitCode/Gitee 上出现 `.github/workflows/mirror.yml` 属正常现象，不影响平台使用；如果在意可忽略，或用 `git filter-repo` 排除（不建议，会破坏提交哈希一致性）。

## 五、验证清单

1. 手动触发一次 `Mirror to GitCode and Gitee`，确认两个 run step 都是 success。
2. 对比三端：`git ls-remote --heads --tags` 输出完全一致。
3. 在 GitHub 测试：推一个新分支 → 两端出现；删掉该分支 → 两端同步消失；打一个测试 tag → 两端出现，再删 → 两端删除。
4. 在任一端（如 develop）推送一次常规 commit，确认两端同时出现新提交。
5. 修改 Gitee 的 token 为错误值验证失败告警是否醒目，再恢复。
