# 项目状态

> 这里放会变的东西：进度、待办、待定问题。稳定规则在 [AGENTS.md](../AGENTS.md)
> 这个文档由 AI Agent 维护。Agent 读这个，但是记得做完要在这里同步！

## 当前阶段

阶段 1「可运行骨架」已完成，等待 PR 合并；下一步进入阶段 2「列表页」。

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

## 当前分支

- `feat/simple-http-server` 已推送。
- PR 待开或待合；合并后从 `main` 开阶段 2 的分支。

## 下一步

按这个顺序，每一步都能单独运行：

1. **列表页-抓取**：`net/http` 最小 GET，`--fetch` 打印状态码和正文。
2. **列表页-解析**：fixtures 离线解析，`--parse` 打印标题和 `strategy`。
3. **列表页-接口与页面**：`/api/items` + 内嵌页面。
4. **落库**：SQLite、`store/db`，重启后数据还在。
5. **详情页**：正文、字段、摘要、附件标记。
6. **调度与提醒**：后台线程、已读/稍后/忽略、统计。
7. **配置与打包**：`config/*.json`、`demo.db`、WebView2、Release。

## 待建

- `src/net/http.cpp`
- `src/parse/html.cpp`、`list.cpp`、`fields.cpp`、`tag.cpp`
- `src/store/db.h`、`db.cpp`
- `src/view/viewmodel.cpp`、`view_json.cpp`
- `config/sites.json`、`tags.json`、`fields.json`
- `web/index.html`、`app.css`、`app.js`
- `tools/embed.py`
- `tests/test_main.cpp`
- `docs/api.md`、`web/mock.json`、`docs/ai-usage.md`

## 待定

- 桌面壳：WebView2，阶段 7 接入。
- `data/demo.db`：抓取跑通后生成。
- 老师机器能否访问校园网：决定 `demo.db` 是否必须。
- 代码风格清理：include 顺序、`started_` 命名、204 分支多余赋值；不挡功能。

## 最近验证

2026-11-16：Release x64 编译通过；浏览器首页、`/api/health`、204 响应、405 响应手动测试通过。未跑自动化测试。
