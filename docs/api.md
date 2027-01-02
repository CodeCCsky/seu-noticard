# JSON 接口

本文件是前端依赖的接口契约。
本地服务只绑定 `127.0.0.1`，目前暂不对局域网开放。

## 通用约定

- 响应统一使用 `Content-Type: application/json; charset=utf-8`。
- 时间字段一律是 Unix 秒整数；日期字段一律是 `YYYY-MM-DD` 字符串。
- 中文直接输出 UTF-8，不做 `\u` 转义。
- 请求体上限 4 KB；服务端只按 `Content-Length` 读取，不解析 multipart。
- 筛选参数 `rail`、`tag` 传 `all` 表示全部，缺省或空也按全部处理。
- `rails`、`tag_rails` 的元素都是 `{ "key": string, "name": string, "count": int }`。
  `name` 是界面显示的中文名，`key` 是筛选用的标识。

## GET /api/items

取列表页的一帧数据。由 `build_view()` 做过滤、排序和计数，再由 `to_json()` 序列化。

### 查询参数

| 参数   | 必填 | 默认  | 说明                                           |
| ------ | ---- | ----- | ---------------------------------------------- |
| `rail` | 否   | `all` | 栏目，`all` 或 `site/channel`，例如 `jwc/jwxx` |
| `tag`  | 否   | `all` | 主题，`all` 或 8 类 key 之一                   |

### 响应

| 字段              | 类型   | 说明                                  |
| ----------------- | ------ | ------------------------------------- |
| `ok`              | bool   | 固定为 `true`                         |
| `rail`            | string | 当前栏目筛选，`all` 表示全部          |
| `tag`             | string | 当前主题筛选，`all` 表示全部          |
| `status`          | string | 顶栏文字，由 C++ 拼好                 |
| `crawling`        | bool   | 后台是否正在抓取                      |
| `pending_details` | int    | 待补全（待抓详情）的条数              |
| `next_crawl_at`   | int    | 下次抓取时间，Unix 秒                 |
| `rails`           | array  | 栏目及计数，元素为 `{key,name,count}` |
| `tag_rails`       | array  | 主题及计数，元素为 `{key,name,count}` |
| `items`           | array  | 当前筛选下的条目，见下表              |

### `items[]`

| 字段             | 类型     | 说明                                                           |
| ---------------- | -------- | -------------------------------------------------------------- |
| `id`             | int      | 主键                                                           |
| `title`          | string   | 标题                                                           |
| `url`            | string   | 原文链接，绝对地址                                             |
| `site`           | string   | 站点 key，例如 `jwc`                                           |
| `channel`        | string   | 栏目 key，例如 `jwxx`                                          |
| `site_name`      | string   | 站点显示名，例如 `教务处`                                      |
| `published_at`   | string   | 发布日期 `YYYY-MM-DD`                                          |
| `is_new`         | bool     | 今天首次出现                                                   |
| `tags`           | string[] | 主题 key 数组，没有时输出 `[]`                                 |
| `card`           | object   | `{time,place,host,deadline}`，四个值都是字符串，空串表示没抽到 |
| `confidence`     | int      | 0–100                                                          |
| `summary`        | string   | 正文前 200 字，可能为空串                                      |
| `has_attachment` | bool     | 是否有附件                                                     |
| `detail_status`  | int      | 0 待抓 / 1 成功 / 2 失败 / 3 跳过                              |
| `state`          | int      | 0 新 / 1 已读 / 2 稍后 / 3 隐藏                                |
| `remind_at`      | int      | 提醒时间，Unix 秒，0 表示没有                                  |
| `deadline_known` | bool     | 截止日期是否解析成功；为 false 时倒计时不显示                  |
| `days_left`      | int      | 距截止的天数，负数表示已过；仅在 `deadline_known=true` 时有效   |
| `reminder_due`   | bool     | 提醒到期，需要置顶并标红                                       |

排序规则：`reminder_due` 降序 → `published_at` 降序 → `id` 降序。

完整样例见 [`web/mock.json`](../web/mock.json)。它覆盖了 `detail_status=0`、`summary` 为空、`has_attachment=true` 三种情况。

## POST /api/state

修改一条通知的阅读状态或稍后提醒。

### 查询参数

| 参数    | 必填            | 说明               |
| ------- | --------------- | ------------------ |
| `id`    | 是              | 条目 id            |
| `state` | 是              | `read` 或 `snooze` |
| `at`    | `snooze` 时必填 | 提醒时间，Unix 秒  |

- `state=read`：把条目设为已读，`remind_at` 清零。
- `state=snooze`：把条目设为稍后提醒，`remind_at` 取 `at`。
- 隐藏（`dismissed`）的请求形式尚未定义，本版不接受。

### 响应

```json
{"ok":true,"id":42,"state":1,"remind_at":0}
```

## 当前实现

- `GET /api/items` 先返回 `web/mock.json` 的固定内容，暂时忽略 `rail` 和 `tag` 查询参数。
- `POST /api/state` 尚未实现。
