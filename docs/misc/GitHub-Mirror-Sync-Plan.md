# GitHub 仓库自动镜像同步方案（GitCode / Gitee）

## 背景

nim_duilib 的主仓库托管在 GitHub：`https://github.com/rhett-lee/nim_duilib.git`。

当前仓库情况：

- 长期分支：`main`、`develop`、`develop2`、`develop-cpp17`（另有历史分支 `develop_gdiplus.deprecated`）
- 标签：7 个
- 未使用 Git LFS，仓库体积约 200MB（pack）
- `main` 和 `develop` 已有 `.github/workflows/ci.yml`

目标：当 GitHub 仓库内容变化时，自动同步到以下两个只读镜像仓库：

- GitCode：`https://gitcode.com/rhett-lee/nim_duilib.git`
- Gitee：`https://gitee.com/rhett-lee/nim_duilib.git`

## 一、方案选型

| 方案 | 实时性 | 处理分支/标签删除、强制推送 | 维护成本 | 结论 |
|---|---|---|---|---|
| **GitHub Actions 主动推送**（`git push --mirror` 到 GitCode/Gitee） | push 后秒级 | 完整支持 | 低（只在 GitHub 仓库存一份 workflow） | **已采用** |
| Gitee/GitCode 平台自带的“仓库镜像” | 平台定时拉取，通常有延迟/次数限制，Gitee 多为手动同步 | 弱 | 低 | 仅作备用/兜底 |
| 自建服务器 cron 拉取推送 | 定时 | 完整 | 需要一台常开机器 | 不必要 |

**核心思路：GitHub 是唯一写入源（single source of truth），镜像仓库保持只读**。在 GitHub 仓库中放一个 GitHub Actions workflow，每当发生 `push`、分支或标签被删除（`delete`）、定时校准（`schedule`）或手动触发（`workflow_dispatch`）时，运行器先把仓库完整裸克隆下来，再把所有 refs 强制镜像推送到 GitCode 和 Gitee。

```
开发者 push / 删分支 / 打 tag
        │
        ▼
   GitHub 仓库 ──► GitHub Actions (mirror.yml，Gitee / GitCode 并行 job)
        │                 │ git clone --bare
        │                 ▼
        │           git push --mirror
        │            ├──► gitcode.com/rhett-lee/nim_duilib
        │            └──► gitee.com/rhett-lee/nim_duilib
        └─ schedule 每天兜底一次（补齐漏触发/失败重试）
```

## 二、前置准备（已完成）

1. **在 GitCode、Gitee 各建一个公开空仓库** `nim_duilib`，不初始化 README/.gitignore/License，保持完全空仓；不开启分支保护，否则强制推送会被拒绝。
2. **生成访问令牌**：
   - Gitee：设置 → 私人令牌，勾选 `projects`（仓库读写）。
   - GitCode：个人设置 → 访问令牌，勾选仓库读写权限。
3. **在 GitHub 仓库的 Settings → Secrets and variables → Actions 中添加 4 个 Secret**：
   - `GITEE_USERNAME` / `GITEE_TOKEN`
   - `GITCODE_USERNAME` / `GITCODE_TOKEN`
   - 用户名用账号的**用户名/命名空间**（本项目均为 `rhett-lee`），不是邮箱或昵称。
4. 镜像仓库路径与 GitHub 保持同名，默认分支统一为 `main`。

## 三、Workflow 设计

实际使用的 workflow 为 `.github/workflows/mirror.yml`（`main`、`develop`、`develop-cpp17` 分支均已包含；`develop2` 尚未合并）：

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
    name: 推送到 ${{ matrix.name }}
    runs-on: ubuntu-latest
    timeout-minutes: 25
    strategy:
      fail-fast: false
      matrix:
        include:
          - name: Gitee
            host: gitee.com
            repo: rhett-lee/nim_duilib.git
            user_secret: GITEE_USERNAME
            token_secret: GITEE_TOKEN
          - name: GitCode
            host: gitcode.com
            repo: rhett-lee/nim_duilib.git
            user_secret: GITCODE_USERNAME
            token_secret: GITCODE_TOKEN
    steps:
      - name: 检查目标站点连通性
        run: |
          curl -sS -o /dev/null --max-time 20 \
            -w "connect=%{time_connect}s tls=%{time_appconnect}s total=%{time_total}s http=%{http_code}\n" \
            "https://${{ matrix.host }}/" || true

      - name: 裸克隆 GitHub 仓库
        run: |
          set -euo pipefail
          git clone --bare "https://github.com/${GITHUB_REPOSITORY}.git" repo.git

      - name: 推送到 ${{ matrix.name }}
        env:
          GIT_USER: ${{ secrets[matrix.user_secret] }}
          GIT_TOKEN: ${{ secrets[matrix.token_secret] }}
          TARGET_HOST: ${{ matrix.host }}
          TARGET_REPO: ${{ matrix.repo }}
        run: |
          set -euo pipefail
          # 禁用交互式账号密码提示：凭据无效时立即报错，而不是等待输入直到超时
          export GIT_TERMINAL_PROMPT=0
          cd repo.git
          # 凭据通过 credential helper 从环境变量读取，不出现在命令行和日志中
          git config credential.helper '!f() { echo "username=${GIT_USER}"; echo "password=${GIT_TOKEN}"; }; f'
          # Gitee 大仓库推送建议：避免 HTTP/2 推送异常，放宽单次上传缓冲
          git config http.version HTTP/1.1
          git config http.postBuffer 524288000
          # 连续 60 秒传输速度低于 1KB/s 视为网络卡死，主动中止本次推送
          git config http.lowSpeedLimit 1000
          git config http.lowSpeedTime 60
          for attempt in 1 2; do
            echo "=== 第 ${attempt} 次尝试推送到 ${TARGET_HOST} ==="
            if timeout 600 git push --mirror --progress "https://${TARGET_HOST}/${TARGET_REPO}"; then
              echo "=== 推送到 ${TARGET_HOST} 成功 ==="
              exit 0
            fi
            echo "=== 第 ${attempt} 次推送失败，10 秒后重试 ==="
            sleep 10
          done
          echo "=== 推送到 ${TARGET_HOST} 最终失败 ==="
          exit 1
```

设计要点说明：

- **为什么用 `git clone --bare` + `git push --mirror`**：普通裸克隆只拉取 `refs/heads/*` 和 `refs/tags/*`，不会像 `git clone --mirror` 那样把 GitHub 的 `refs/pull/*` 也拉下来；随后推送的 `--mirror` 会把本地所有 refs 强制同步到目标，并**自动删除目标上多余的分支和标签**，因此天然支持强推、删除分支、删除 tag，不需要自己写删除逻辑。
- **并行 job（matrix）**：Gitee 与 GitCode 各自独立克隆并推送，互不阻塞；原串行版本中 Gitee 卡住会导致 GitCode 永远轮不到执行。
- **超时与重试**：单次 `git push` 用 `timeout 600` 限制为 10 分钟，失败后 10 秒重试一次；配合 `http.lowSpeedLimit/lowSpeedTime`，链路卡死不会一直拖到 job 超时。job 总超时 25 分钟，两个目标都失败时 job 显示失败。
- **非交互与凭据安全**：`GIT_TERMINAL_PROMPT=0` 让凭据错误立即失败而不是等待输入；凭据通过 credential helper 从环境变量提供，不拼进 URL，也不出现在命令行参数中；GitHub Actions 会自动在日志中脱敏 secrets。
- **进度与连通性可观测**：`--progress` 输出上传进度；推送前用 `curl` 打印目标站点的连接/TLS 耗时，便于区分“认证失败”与“网络慢/卡住”。
- **为什么加 `schedule`**：GitHub Actions 只有在被推送的分支上存在 workflow 文件时才会触发 `push` 事件。目前 `main`、`develop`、`develop-cpp17` 已包含该文件；`develop2` 或新分支即使首推漏同步，最多一天内由定时任务补上，也可以随时用 `workflow_dispatch` 手动触发。
- **并发控制**：通过 `concurrency` 串行执行工作流运行，避免两次 push 同时向镜像推送造成竞争；不取消进行中的任务，防止半同步状态。

## 四、需要注意的坑

1. **海外 runner 首次全量推送 Gitee 容易超时**：GitHub 托管 runner 位于海外，向 Gitee 上传约 200MB 全量历史时链路极慢或卡死。实测 GitCode 全量同步成功，而 Gitee 单次推送会一直卡到超时（改进后两次 600 秒尝试均超时）。解决办法是先做一次**种子同步**，之后 Actions 只推增量（通常几 MB，实测可在秒级完成）。
2. **种子同步方法（Gitee 首次初始化）**：
   - 从已同步成功的 GitCode 裸克隆一份（境内速度远快于 GitHub）：

     ```powershell
     git clone --bare https://gitcode.com/rhett-lee/nim_duilib.git gitee-seed.git
     cd gitee-seed.git
     $env:GIT_USER = 'rhett-lee'
     $env:GIT_TOKEN = '<GITEE_TOKEN>'
     git -c credential.helper='!f() { echo "username=$GIT_USER"; echo "password=$GIT_TOKEN"; }; f' push --mirror https://gitee.com/rhett-lee/nim_duilib.git
     ```

   - 或使用 Gitee/GitCode 平台自带的“导入仓库/仓库镜像”功能从 GitHub 拉取一次全量。
   - 种子推送前先取消正在运行的 GitHub Actions 镜像任务，避免与手动推送并发写 Gitee。
3. **镜像仓默认分支**：首次同步后平台默认分支可能是 `develop` 或 `master`，导致仓库首页只显示该分支（其他分支其实已存在）。到 GitCode/Gitee 仓库设置里把默认分支改为 `main`。
4. **workflow 文件必须在对应分支上**：`develop2` 目前没有 `.github/workflows/mirror.yml`，直接向该分支 push 不会实时触发同步；将 workflow 合并进该分支后即可实时同步。
5. **平台限制**：Gitee 免费仓库有仓库容量上限（约 500MB）和单文件大小限制，当前 200MB 没问题；但后续如果引入大二进制依赖，可能触达上限，届时改用 `git lfs` 或改用可配置的外部托管。
6. **不要在镜像仓提交代码**：GitCode/Gitee 上的任何直接修改都会被下一次同步覆盖；如需收集社区 PR/MR，约定在 GitHub 提交，镜像仓只读。
7. **GitHub Actions 额度**：公开仓库的 Actions 免费，每天一次兜底 + 每次 push 一次，成本可忽略。
8. **workflow 自身会被同步过去**：GitCode/Gitee 上出现 `.github/workflows/mirror.yml` 属正常现象，不影响平台使用。

## 五、验证清单

1. 手动触发一次 `Mirror to GitCode and Gitee`，确认「推送到 Gitee」「推送到 GitCode」两个 job 均为 success。
2. 对比三端：`git ls-remote --heads --tags` 输出完全一致。
3. 在 GitHub 测试：推一个新分支 → 两端出现；删掉该分支 → 两端同步消失；打一个测试 tag → 两端出现，再删 → 两端删除。
4. 在 GitHub 推送一次常规 commit，确认两端同时出现新提交。
5. 检查 Gitee/GitCode 默认分支均为 `main`。

## 六、实施记录（2027-01-02）

1. 完成前置准备：创建 GitCode、Gitee 空仓库并配置 GitHub Actions Secrets。
2. 在 `develop` 新增 `mirror.yml`（串行版）；首次运行 `裸克隆 GitHub 仓库` 6 秒成功，但 `推送到 Gitee` 卡住约 30 分钟直至 job 超时，GitCode 步骤被跳过，两个镜像仓均为空。
3. 改造 workflow：拆分 Gitee/GitCode 并行 job，增加非交互凭据注入、HTTP 参数、低速断开、单次推送 600 秒超时与重试、连通性探测与进度输出。
4. 再次运行：GitCode job 全量同步成功；Gitee job 两次 600 秒尝试均超时失败（步骤耗时约 20 分钟）。
5. 采用种子同步：从 GitCode 裸克隆（约 200.7MB，5 个分支 + 7 个标签，与 GitHub refs 一致），手动 `git push --mirror` 到 Gitee 成功；Gitee 默认分支调整为 `main`。
6. 此后再次触发 workflow 验证增量同步通过，三端分支/标签一致。
7. 将最终版 `mirror.yml` 合并到 `develop-cpp17` 分支（`develop2` 暂未合并）。
