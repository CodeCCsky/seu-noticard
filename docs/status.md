# 项目状态

> 这里放会变的东西：进度、待办、待定问题。稳定规则在 [AGENTS.md](../AGENTS.md)
> 这个文档由 AI Agent 维护。Agent 读这个，但是记得做完要在这里同步！

## 当前阶段

阶段 2「列表页」第二步：`net/http` 已完成，`parse/html`、`parse/list` 还没开始。

## 已完成

- 数据模型 `src/model/types.h`
- 纯函数接口 `src/util/text.h`、`src/util/date.h`
- 页面快照 `fixtures/`（3 个列表页 + 6 个详情页）
- 两份学习文档
- `AGENTS.md`、README 骨架、本文件
- CMake + v141/x64、`/utf-8`、`/MT`
- `.clang-format`
- `src/util/status.h`
- 最小 WinSock HTTP 服务：`GET /`、`/api/health`、`/favicon.ico`
- 204 无正文响应、5 秒接收超时、`ShellExecute` 打开浏览器
- 编译、手动 curl、浏览器验证通过
- `src/util/text.cpp`：`lower_ascii`、`trim` 的临时实现，等组员写正式版
- 阶段 2 第一步 `src/net/http.cpp`：
  - 手写 `parse_url`，只支持 http/https，拒绝用户名和 IPv6
  - `WinHttpHandle` RAII 守卫，`connect` → `request` 按序释放
  - GET / POST，请求体、`Content-Type`、自定义头；同名头用 `WINHTTP_ADDREQ_FLAG_REPLACE` 覆盖
  - 状态码、响应头、`final_url`、正文按块读取，8MB 上限
  - `charset` 检测；GBK/GB2312/GB18030 转 UTF-8，其他编码原样返回
  - 同域节流 3 秒；重试超时、连接失败、429、5xx；GET 额外重试 403
  - `ok=0` 且 `status` 有值 = 响应不完整，注释已说明

## 当前分支

- `main` 在 `630da18`，是 PR #2 squash 合并的结果（WinHTTP 抓取已进主线）。
- 阶段 1 的 `feat/simple-http-server` 已合并（PR #1）。
- 下一步从最新 `main` 拉 `feat/parse-html`；当前分支以 `git branch --show-current` 为准。

## 下一步

按这个顺序，每一步都能单独运行：

1. ~~列表页-抓取~~（已完成）
2. **列表页-解析**：按 `find_anchors` → `absolutize_url`/`normalize_url` → `find_blocks` → `parse_list` 的顺序推进；fixtures 离线验证，`--parse` 打印标题和 `strategy`。
3. **列表页-接口与页面**：`/api/items` + 内嵌页面。
4. **落库**：SQLite、`store/db`，重启后数据还在。
5. **详情页**：正文、字段、摘要、附件标记。
6. **调度与提醒**：后台线程、已读/稍后/忽略、统计。
7. **配置与打包**：`config/*.json`、`demo.db`、WebView2、Release。

## 当前阻塞

- 无。`src/net/http.cpp` 已编译并跑通。

## 待建

- `main` 的参数错误分支没有提示：`--fetch` 后参数个数不对时会静默启动服务器
- `src/parse/html.cpp`、`list.cpp`、`fields.cpp`、`tag.cpp`
- `src/util/text.cpp` 正式版（其余函数）
- `src/util/date.cpp`
- `src/proto/json.cpp`
- `src/store/db.h`、`db.cpp`
- `src/view/viewmodel.cpp`、`view_json.cpp`
- `config/sites.json`、`tags.json`、`fields.json`
- `web/index.html`、`app.css`、`app.js`
- `tools/embed.py`
- `tests/test_main.cpp`
- `docs/api.md`、`web/mock.json`、`docs/ai-usage.md`

## 待定

- 解析层接口在重新设计：`list.h`、`fields.h`、`tag.h` 未定稿，框架设计里“接口冻结”的前提暂不适用，按最小实现推进。
- `src/util/text.cpp` 是临时实现，正式版由组员替换；替换时只改本文件，`text.h` 不变。
- 桌面壳：WebView2，阶段 7 接入。
- `data/demo.db`：抓取跑通后生成。
- 老师机器能否访问校园网：决定 `demo.db` 是否必须。
- 交付用 U 盘拷贝，不走 `git archive`；`.gitattributes` 的 `export-ignore` 有意保留，release 包不带 docs/fixtures。
- 代码风格清理：include 顺序、204 分支多余赋值；不挡功能。

## 最近验证

2026-12-05：Debug x64 编译无警告。四条命令手动测试通过（Windows 本机，走校园网）：

- `--fetch https://jwc.seu.edu.cn/jwxx/list.htm` → `status=200`，`bytes=40393`，`content_type=text/html`
- `--fetch http://jwc.seu.edu.cn/` → 跟随跳转，`final_url=https://jwc.seu.edu.cn/`，`bytes=112603`
- `--fetch https://jwc.seu.edu.cn/nonexist.htm` → `status=404`、`ok=1`、`bytes=196`，`charset=iso-8859-1`
- `--post https://httpbin.org/post` → `status=200`，`form.test=1`，请求头含 UA、`Content-Type`、`Content-Length: 6`

2026-11-16：Release x64 编译通过；浏览器首页、`/api/health`、204 响应、405 响应手动测试通过。未跑自动化测试。
