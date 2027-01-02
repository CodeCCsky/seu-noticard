# 项目状态

> 这里放会变的东西：进度、待办、待定问题。稳定规则在 [AGENTS.md](../AGENTS.md)
> 这个文档由 AI Agent 维护。Agent 读这个，但是记得做完要在这里同步！

## 当前阶段

抓取全链路已跑通：列表抓取、详情队列、摘要/字段/标签回写和失败状态落库都已验证。下一步接 `view` 和真实 `/api/items`。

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
- `src/util/text.cpp`：`lower_ascii`、`trim`、`upper_ascii`、`strip_tags` 的临时实现，等组员写正式版
- 阶段 2 第一步 `src/net/http.cpp`：
  - 手写 `parse_url`，只支持 http/https，拒绝用户名和 IPv6
  - `WinHttpHandle` RAII 守卫，`connect` → `request` 按序释放
  - GET / POST，请求体、`Content-Type`、自定义头；同名头用 `WINHTTP_ADDREQ_FLAG_REPLACE` 覆盖
  - 状态码、响应头、`final_url`、正文按块读取，8MB 上限
  - `charset` 检测；GBK/GB2312/GB18030 转 UTF-8，其他编码原样返回
  - 同域节流 3 秒；重试超时、连接失败、429、5xx；GET 额外重试 403
  - `ok=0` 且 `status` 有值 = 响应不完整，注释已说明
- 阶段 2 第二步 `src/parse/html.cpp`：
  - `find_anchors`：单双引号 `href` 都认，跳过 `<aside>` 这类前缀相同的标签，跳过无 `href` 的锚点，文本去内部标签后 `trim`
  - `absolutize_url` / `normalize_url`：相对路径、点段、默认端口、去 `#fragment`
  - `find_blocks`：class 按空白切成类名后全等匹配，同名标签配平，只返回最外层
  - `src/util/html_scan.h/.cpp`：标签边界、标签名、空白判断，`util/text` 和 `parse` 共用
- `src/util/text.cpp` 临时补了 `upper_ascii`、`strip_tags`；`strip_tags` 按任务书 15 条用例通过，`decode_entities`、`truncate_utf8`、`json_escape` 已补；`src/util/date.cpp` 有临时 `parse_loose_ymd`，等组员正式版
- `src/proto/json.cpp`：`Json` 默认构造、移动操作、工厂函数、访问器、`set`/`push`、`dump` 和递归下降 `parse` 已实现并加入 self-test
- `src/app/config.cpp`：读取 `sites.json`、`tags.json`、`fields.json`，缺失文件使用内置默认值；`create_default_config` 写三个模板并覆盖同名文件；配置校验和 self-test 已补齐
- 阶段 2 第二步 `src/parse/list.cpp`：`parse_list` 按 `ListHints` 先走 block 路径，块解析出 0 条时回退 anchor-window；`strategy`、`candidates`、`error` 按设计填写
- 命令行改为「命令 + 子命令」，调试命令统一在 `test` 下：`test net fetch/post`、`test parse anchors/absolute/normalize/blocks/list`、`help`
- 临时验证脚本放在 `.scratch/`，不进版本库
- 阶段 2 第三步 `docs/api.md`、`web/mock.json`、`web/index.html`、`web/app.css`、`web/app.js`：
  - 页面从 `/api/items` 取数据，支持栏目/主题筛选、搜索、紧凑模式、抽屉、暗色模式和侧栏折叠动效
  - `tools/embed.py` 把 web 资源生成 `src/web/assets.cpp`；`server.cpp` 用静态路由表提供 `/`、`/app.css`、`/app.js`、`/api/items`、`/api/health`
  - `/api/items` 目前返回内嵌的 `web/mock.json`，忽略 `rail`/`tag` 过滤
  - Host 校验只接受 `127.0.0.1` 和 `localhost`，拒绝其他 Host，用来防 DNS 重绑定
- 阶段 2 第四步 `src/store/db`：
  - SQLite 3.55.0 已接入；`open`/`migrate` 完成 WAL、`busy_timeout`、外键和三张表/索引
  - `items` 的 `upsert`/`query`/`get`、`set_state`/`due_reminders`/`stats`，以及 `record_run`、`channel_ok`/`channel_fail`、`pending_details`/`save_detail`/`count_pending` 已实现
  - `date::now_unix` 统一取当前时间；`due_reminders` 和 `stats` 接收调用方传入的 `now`
  - `tests/test_main.cpp` 和 `self-test` 命令；store 用例覆盖上述接口
- 阶段 2 第五步「详情页」（已完成）：
  - `util/text` 的 `decode_entities`、`truncate_utf8` 已实现并加入 self-test
  - `parse/html::extract_article` 已实现并加入 self-test
  - `app/tag::classify` 已实现；规则、阈值、排序、最多 3 个标签和 fallback 已加入 self-test
  - `parse/fields::extract` 已实现；前边界、同行多标签、下一行取值、标题后备和 fixture 集成已加入 self-test
  - `app/crawl::process_detail` 已实现；正常页、内嵌 PDF、纯附件页和普通链接已加入 self-test，状态 3 的摘要为空
  - `app/crawl` 已实现列表抓取、外链过滤、详情队列、`save_detail` 回写和 `crawl_runs`/`channel_state` 记录
  - `test crawl list <db>` 和 `test crawl pending <db>` 已接通
  - `net/http` 已开启 WinHTTP 自动跟随重定向，`final_url` 返回重定向后的地址

## 当前分支

- `main` 在 `2117a30`，PR #3（parse HTML 扫描与列表页解析）已 squash 合并。
- 当前分支 `feat/web-page`：阶段 2 第三步页面，以及第四步落库（store、tests）。
- 阶段 1 的 `feat/simple-http-server` 已合并（PR #1）。

## 下一步

按这个顺序，每一步都能单独运行：

1. ~~列表页-抓取~~（已完成）
2. ~~列表页-解析~~（已完成）
3. ~~列表页-接口与页面~~（已完成；`/api/items` 暂为 mock）
4. ~~落库~~（已完成）
5. ~~详情页~~（已完成）
6. **真实接口**：接 `view` 和 `store`，把 `/api/items` 从 mock 换成真实数据。
7. **调度与提醒**：后台线程、已读/稍后/忽略、统计。
8. **打包**：`data/demo.db`、WebView2、Release。

## 当前阻塞

- 无。`parse_list` 的 block 和 anchor-window 路径都已通过 `.scratch` 的 10 条用例。

## 待建

- `src/util/text.cpp` 正式版（其余函数）
- `src/util/date.cpp` 正式版（当前是临时 `parse_loose_ymd`）
- `src/view/viewmodel.cpp`、`view_json.cpp`
- `config/sites.json`、`tags.json`、`fields.json`
- `tests/test_main.cpp` 中其余模块的 self-test 用例（store 用例已有）
- `docs/ai-usage.md`

## 待定

- `find_anchors` 还没解实体：`href` 和 `text` 里的 `&amp;` 原样返回；`decode_entities` 已实现，下一步接上。
- `src/util/text.cpp` 是临时实现，正式版由组员替换；替换时只改本文件，`text.h` 不变。
- 桌面壳：WebView2，阶段 7 接入。
- `data/demo.db`：抓取跑通后生成。
- 老师机器能否访问校园网：决定 `demo.db` 是否必须。
- 交付用 U 盘拷贝，不走 `git archive`；`.gitattributes` 的 `export-ignore` 有意保留，release 包不带 docs/fixtures。
- 代码风格清理：include 顺序、204 分支多余赋值；不挡功能。
- `/api/items` 目前返回内嵌 mock，忽略 `rail`/`tag`；接真实数据前要补 `store`/`view`/`proto/json`，并处理 `ViewModel` 的 `rails`、名称来源和 `tag=all` 归一。
- Host 校验已防 DNS 重绑定；`POST /api/state` 实现时还要加 CSRF 校验（`Origin` 或自定义请求头）。
- PDF 角标目前靠标题/URL 猜；等详情接口有明确字段后再改。
- `channel_state` 读取待定：当前只有 `channel_ok`/`channel_fail` 写入；写到 `app/crawl`/调度器时确认是否需要读取 `fail_streak`、`watermark`、`last_ok_at` 做退避或续抓。需要时再定 `ChannelState` 结构和读取接口，并同步设计文档和测试。`crawl_runs` 是调试表，暂不需要读取接口。

## 最近验证

2027-01-02：真实抓取全流程（lead 在 Windows 运行；AI 未编译）：

- `test crawl list`：3 个栏目全部成功，解析 44 条，新增 38 条
- `test crawl pending`：38 条全部处理完，剩余待抓 0；数据库最终 24 条状态 1、14 条状态 3
- 先失败的 5 条是 `.htm` 返回 301 而 `Http` 未跟随重定向；开启 WinHTTP 自动重定向并接入 aTrust 后全部处理完

2026-12-29：详情页纯函数处理（lead 在 Windows 运行；AI 未编译）：

- 正常正文页、内嵌 PDF、纯附件页和普通链接用例通过
- 状态 3 校验摘要为空、`has_attachment` 为真；普通链接不会被误判为附件


2026-12-28：配置加载与默认模板（lead 在 Windows 运行；AI 未编译）：

- `create_default_config`、`load_config` 以及缺文件、阈值覆盖、非法 JSON、非法 host 用例通过


2026-12-28：JSON 解析与序列化（lead 在 Windows 运行；AI 未编译）：

- `Json` 解析、构造、`dump` 和 `json_escape` 用例通过
- 覆盖默认 Null、移动后源对象归 Null、转义、数字、数组、对象、错误输入与输出复位

2026-12-26：字段和标签解析（lead 在 Windows 运行；AI 未编译）：

- `self-test` 输出“通过 1455 项，失败 0 项”
- 覆盖 `tag::classify` 的评分、阈值、排序、最多 3 个标签和 fallback；`fields::extract` 的行首/边界、同行多标签、下一行取值、标题后备，以及 jobfair、转专业详情页 fixture

2026-12-22：store/db 自测（lead 在 Windows 运行；AI 未编译）：

- `self-test` 输出“通过 1296 项，失败 0 项”
- 覆盖 `open`/`migrate`、`upsert`、`get`、`query`、`set_state`、`due_reminders`、`stats`、`record_run`、`channel_fail`、`pending_details`、`count_pending`、`channel_ok`、`save_detail`

2026-12-19：列表页与临时接口（lead 在 Windows 上编译运行；AI 用 Chrome 无头模式检查页面，暗色主题）：

- `GET /api/items` 与静态资源由内嵌资源提供；lead 用 curl 验证 Host 为 `127.0.0.1:8787`、`localhost:8787` 时返回 200，Host 为 `evil.com` 时返回 403
- 1378 和 512 两种视口下渲染 6 张卡片，抽屉、搜索、紧凑模式、侧栏折叠/展开正常，页面无横向溢出
- 亮色主题未实际截图验证
- 注意：`/api/items` 仍是 mock，筛选参数暂不生效

2026-12-17：`parse/list` 离线验证（Windows，Debug x64；`.scratch/test_parse_list_with_batch.py`，lead 运行）：

- block 路径 6 条：三个列表页 items=15/15/14，candidates=15，strategy=block；含 `date-class` 为空的情况
- fallback 4 条：jwxx/xjgl/xsc 的 anchor-window items=15/15/14，candidates=79/80/62；`date-class` 填错也会回退
- 10 条用例全部 PASS

2026-12-16：`parse/html` 离线验证（Windows，Debug x64；临时脚本在 `.scratch/`）：

- 9 个 fixture 的锚点数：59/59/62/61/33/34/79/80/62，与独立脚本一致
- `parse blocks` 5 条用例通过（15/15/15/0/15）
- `parse absolute` 7 条用例通过，含 `//host/path`、`#top`、`javascript:`
- `strip_tags` 任务书 15 条用例通过（MinGW g++ 单文件编译，不是 MSVC 构建）
- `normalize_url` 5 条用例通过
- `fixtures/README_fixtures.md` 第 2、7 条回归点改成和当前快照一致

2026-12-05：Debug x64 编译无警告。四条命令手动测试通过（Windows 本机，走校园网）：

- `--fetch https://jwc.seu.edu.cn/jwxx/list.htm` → `status=200`，`bytes=40393`，`content_type=text/html`
- `--fetch http://jwc.seu.edu.cn/` → 跟随跳转，`final_url=https://jwc.seu.edu.cn/`，`bytes=112603`
- `--fetch https://jwc.seu.edu.cn/nonexist.htm` → `status=404`、`ok=1`、`bytes=196`，`charset=iso-8859-1`
- `--post https://httpbin.org/post` → `status=200`，`form.test=1`，请求头含 UA、`Content-Type`、`Content-Length: 6`

2026-11-16：Release x64 编译通过；浏览器首页、`/api/health`、204 响应、405 响应手动测试通过。未跑自动化测试。
