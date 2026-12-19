/*
本文件由 tools/embed.py 生成，不要手工修改。
源文件：web/index.html、web/app.css、web/app.js、web/mock.json
生成命令：python tools/embed.py
*/
#include "web/assets.h"

namespace nc {
namespace web {
namespace assets {

const char* index_html() {
    return R"nc_asset(<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="color-scheme" content="light dark">
  <title>seu-noticard · 东南大学通知台</title>
  <link rel="stylesheet" href="app.css">
</head>
<body>
  <svg width="0" height="0" class="symbols" aria-hidden="true">
    <symbol id="i-menu" viewBox="0 0 24 24"><path d="M3 6h18M3 12h18M3 18h18"/></symbol>
    <symbol id="i-search" viewBox="0 0 24 24"><path d="M18 10.5a7.5 7.5 0 1 1-15 0 7.5 7.5 0 0 1 15 0ZM16 16l5 5"/></symbol>
    <symbol id="i-refresh" viewBox="0 0 24 24"><path d="M20 5v6h-6M20 11a8 8 0 1 0-1.1 5"/></symbol>
    <symbol id="i-close" viewBox="0 0 24 24"><path d="M5 5l14 14M19 5 5 19"/></symbol>
    <symbol id="i-inbox" viewBox="0 0 24 24"><path d="M3 13l3-9h12l3 9v6a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1ZM3 13h5l2 3h4l2-3h5"/></symbol>
    <symbol id="i-book" viewBox="0 0 24 24"><path d="M12 6Q8 3 2 5v14q6-2 10 1 4-3 10-1V5q-6-2-10 1v14"/></symbol>
    <symbol id="i-profile" viewBox="0 0 24 24"><path d="M3 5h18v14H3zM15 10h3m-3 4h3M11 10a2 2 0 1 1-4 0 2 2 0 0 1 4 0ZM6 16q3-5 6 0"/></symbol>
    <symbol id="i-news" viewBox="0 0 24 24"><path d="M3 10v4h4l12 5V5L7 10H3Zm4 0v4l2 6H6l-2-6m18-4v4"/></symbol>
    <symbol id="i-topics" viewBox="0 0 24 24"><path d="M4 4h6v6H4zM14 4h6v6h-6zM4 14h6v6H4zM14 14h6v6h-6z"/></symbol>
    <symbol id="i-course" viewBox="0 0 24 24"><path d="M5 3.5h14V21H5a2 2 0 0 1-2-2V6a2.5 2.5 0 0 1 2-2.5ZM3 19q0-2 2-2h14M8 8h6"/></symbol>
    <symbol id="i-exam" viewBox="0 0 24 24"><path d="M8 5H5v16h14V5h-3M8 3h8v4H8zM8 14l3 3 5-6"/></symbol>
    <symbol id="i-lecture" viewBox="0 0 24 24"><path d="M15.5 11a3.5 3.5 0 0 1-7 0V6a3.5 3.5 0 0 1 7 0ZM5 11a7 7 0 0 0 14 0m-7 7v4"/></symbol>
    <symbol id="i-contest" viewBox="0 0 24 24"><path d="M7 4h10v5q0 6-5 6T7 9ZM7 6H3q0 7 5 6m9-6h4q0 7-5 6m-4 3v5m-4 1h8"/></symbol>
    <symbol id="i-recommend" viewBox="0 0 24 24"><path d="M2 9l10-5 10 5-10 5ZM6 11v6q6 5 12 0v-6m4-2v7"/></symbol>
    <symbol id="i-award" viewBox="0 0 24 24"><path d="M18 9a6 6 0 1 1-12 0 6 6 0 0 1 12 0ZM8 14l-1 7 5-3 5 3-1-7"/></symbol>
    <symbol id="i-training" viewBox="0 0 24 24"><path d="M12 21v-7C12 8 16 5 21 5c0 6-3 9-9 9Zm0 3c-6 0-9-3-9-9 5 0 9 3 9 9Z"/></symbol>
    <symbol id="i-other" viewBox="0 0 24 24"><path d="M3 4h8l10 10-7 7L3 10ZM8 8h.1"/></symbol>
    <symbol id="i-bell" viewBox="0 0 24 24"><path d="M5 17h14l-1.5-3V9a5.5 5.5 0 0 0-11 0v5ZM10 20q2 2 4 0M12 2v1.5"/></symbol>
    <symbol id="i-clip" viewBox="0 0 24 24"><path d="M20 11 11 20a5.5 5.5 0 0 1-7.8-7.8l9.3-9.3a3.5 3.5 0 0 1 5 5l-9.3 9.3a1.5 1.5 0 0 1-2.1-2.1L14 7.2"/></symbol>
    <symbol id="i-calendar" viewBox="0 0 24 24"><path d="M4 5h16v16H4zM8 3v4m8-4v4M4 10h16"/></symbol>
    <symbol id="i-pin" viewBox="0 0 24 24"><path d="M19 10q0 5-7 12-7-7-7-12a7 7 0 0 1 14 0ZM14.5 10a2.5 2.5 0 1 1-5 0 2.5 2.5 0 0 1 5 0Z"/></symbol>
    <symbol id="i-clock" viewBox="0 0 24 24"><path d="M21 12a9 9 0 1 1-18 0 9 9 0 0 1 18 0ZM12 7v5l3 2"/></symbol>
    <symbol id="i-external" viewBox="0 0 24 24"><path d="M14 4h6v6m0-6-9 9M9 5H4v15h15v-5"/></symbol>
    <symbol id="i-dense" viewBox="0 0 24 24"><path d="M3 5h18M3 10h18M3 15h18M3 20h18"/></symbol>
    <symbol id="i-normal" viewBox="0 0 24 24"><path d="M3 5h18M3 12h18M3 19h18"/></symbol>
    <symbol id="i-up" viewBox="0 0 24 24"><path d="M6 15l6-6 6 6"/></symbol>
    <symbol id="i-down" viewBox="0 0 24 24"><path d="M6 9l6 6 6-6"/></symbol>
  </svg>

  <header class="topbar">
    <div class="brand">
      <button class="icon-button" id="menu" type="button" aria-controls="filters" aria-expanded="true" aria-label="切换筛选栏" title="切换筛选栏"><svg class="icon" aria-hidden="true"><use href="#i-menu"/></svg></button>
      <svg class="logo" viewBox="0 0 32 32" aria-hidden="true">
        <rect x="1.5" y="4" width="25" height="22" rx="5" fill="#a8c7fa" transform="rotate(-10 14 15)"/>
        <rect x="5" y="7" width="27" height="23" rx="5" fill="#0b57d0"/>
        <path fill="white" d="M17.5 13v-1a1 1 0 0 1 2 0v1a5 5 0 0 1 4 5v2l1.5 2a.65.65 0 0 1-.52 1.04H12.52A.65.65 0 0 1 12 22l1.5-2v-2a5 5 0 0 1 4-5Zm-1 11.5h4a2 2 0 0 1-4 0Z"/>
      </svg>
      <div class="brand-name">
        东南大学通知台
        <small class="brand-sub">seu-noticard</small>
      </div>
    </div>

    <form class="find" id="find" role="search">
      <svg class="icon" aria-hidden="true"><use href="#i-search"/></svg>
      <input id="query" type="search" autocomplete="off" placeholder="查找当前列表中的通知" aria-label="查找当前列表中的通知">
      <span role="status" id="find-status"></span>
      <div class="find-actions" hidden>
        <button class="icon-button" id="previous" type="button" aria-label="上一条" title="上一条"><svg class="icon" aria-hidden="true"><use href="#i-up"/></svg></button>
        <button class="icon-button" type="submit" aria-label="下一条" title="下一条"><svg class="icon" aria-hidden="true"><use href="#i-down"/></svg></button>
        <button class="icon-button" id="clear" type="button" aria-label="清空查找" title="清空查找"><svg class="icon" aria-hidden="true"><use href="#i-close"/></svg></button>
      </div>
    </form>

    <div class="topbar-crawl">
      <span id="pending-details" hidden></span>
      <span id="crawl-next"></span>
      <button class="icon-button" id="refresh" type="button" aria-label="刷新列表" title="刷新列表">
        <svg class="icon" id="crawl-icon" aria-hidden="true"><use href="#i-refresh"/></svg>
      </button>
    </div>
  </header>

  <div class="layout">
    <aside id="filters" class="sidebar" aria-label="筛选通知">
      <nav aria-label="栏目筛选">
        <h2 class="sidebar-title">栏目</h2>
        <ul class="rail-list" id="rail-list"></ul>
      </nav>
      <nav aria-label="主题筛选">
        <h2 class="sidebar-title">主题</h2>
        <ul class="rail-list" id="tag-list"></ul>
      </nav>
    </aside>

    <main class="main">
      <header class="toolbar">
        <h1 id="heading">全部通知</h1>
        <p id="status" role="status">加载中…</p>
        <div class="density" role="group" aria-label="列表密度">
          <button type="button" id="normal" aria-label="标准列表" title="标准列表" aria-pressed="true"><svg class="icon" aria-hidden="true"><use href="#i-normal"/></svg></button>
          <button type="button" id="dense" aria-label="紧凑列表" title="紧凑列表" aria-pressed="false"><svg class="icon" aria-hidden="true"><use href="#i-dense"/></svg></button>
        </div>
      </header>
      <div class="results">
        <div class="cards" id="cards" aria-live="polite" aria-busy="true">
          <article class="card skeleton" aria-hidden="true">
            <span class="sk sk-tag"></span>
            <span class="sk sk-title"></span>
            <span class="sk sk-line"></span>
            <span class="sk sk-line short"></span>
          </article>
          <article class="card skeleton" aria-hidden="true">
            <span class="sk sk-tag"></span>
            <span class="sk sk-title"></span>
            <span class="sk sk-line"></span>
            <span class="sk sk-line short"></span>
          </article>
          <article class="card skeleton" aria-hidden="true">
            <span class="sk sk-tag"></span>
            <span class="sk sk-title"></span>
            <span class="sk sk-line"></span>
            <span class="sk sk-line short"></span>
          </article>
          <article class="card skeleton" aria-hidden="true">
            <span class="sk sk-tag"></span>
            <span class="sk sk-title"></span>
            <span class="sk sk-line"></span>
            <span class="sk sk-line short"></span>
          </article>
          <article class="card skeleton" aria-hidden="true">
            <span class="sk sk-tag"></span>
            <span class="sk sk-title"></span>
)nc_asset"
        R"nc_asset(            <span class="sk sk-line"></span>
            <span class="sk sk-line short"></span>
          </article>
          <article class="card skeleton" aria-hidden="true">
            <span class="sk sk-tag"></span>
            <span class="sk sk-title"></span>
            <span class="sk sk-line"></span>
            <span class="sk sk-line short"></span>
          </article>
        </div>
        <p class="empty" id="empty" hidden>这个分类下还没有通知。</p>
      </div>
    </main>
  </div>

  <div class="overlay" id="overlay" aria-hidden="true"></div>
  <aside class="drawer" id="drawer" role="dialog" aria-modal="true" aria-hidden="true" aria-label="通知详情">
    <header class="drawer-head">
      通知详情
      <button class="icon-button" id="drawer-close" type="button" aria-label="关闭详情" title="关闭详情"><svg class="icon" aria-hidden="true"><use href="#i-close"/></svg></button>
    </header>
    <div class="drawer-body" id="drawer-body"></div>
  </aside>

  <noscript>
    <p class="noscript">需要启用 JavaScript 才能加载通知。</p>
  </noscript>

  <script src="app.js"></script>
</body>
</html>
)nc_asset";
}

const char* app_css() {
    return R"nc_asset(:root {
  color-scheme: light dark;
  --bg: #f8fafd;
  --paper: #fff;
  --soft: #edf2fa;
  --active: #d3e3fd;
  --new-bg: #f0f6ff;
  --row-hover: rgba(32, 33, 36, .05);
  --hover: #f0f4f9;
  --ink: #1f1f1f;
  --muted: #444746;
  --line: #e0e3e7;
  --blue: #0b57d0;
  --on-blue: white;
  --danger: #b3261e;
  --nav: 264px;
}

@media (prefers-color-scheme: dark) {
  :root {
    --bg: #131416;
    --paper: #1e1f20;
    --soft: #282c32;
    --active: #004a77;
    --new-bg: #202b39;
    --row-hover: rgba(255, 255, 255, .07);
    --hover: #303134;
    --ink: #e3e3e3;
    --muted: #c4c7c5;
    --line: #444746;
    --blue: #a8c7fa;
    --on-blue: #062e6f;
    --danger: #ffb4ab;
  }
}

* { box-sizing: border-box; }
[hidden] { display: none !important; }
body, h1, h2, h3, p, ul, dl, dd { margin: 0; }

body {
  height: 100vh;
  height: 100dvh;
  display: flex;
  flex-direction: column;
  background: var(--bg);
  color: var(--ink);
  font: 14px/1.5 "Google Sans", Inter, "Segoe UI", "PingFang SC", "Noto Sans SC", "Microsoft YaHei", sans-serif;
  font-variant-numeric: tabular-nums;
  -webkit-text-size-adjust: 100%;
}

button, input {
  border: 0;
  padding: 0;
  background: transparent;
  color: inherit;
  font: inherit;
}

button { cursor: pointer; }
button:hover { background: var(--hover); }
:focus-visible { outline: 2px solid var(--blue); outline-offset: -2px; }

.symbols { position: absolute; }
.icon {
  width: 20px;
  height: 20px;
  flex: none;
  fill: none;
  stroke: currentColor;
  stroke-width: 1.8;
  stroke-linecap: round;
  stroke-linejoin: round;
}

.icon-button, .density button {
  display: grid;
  place-items: center;
  flex: none;
  width: 40px;
  height: 40px;
  border-radius: 100px;
  color: var(--muted);
}

/* 顶栏与左侧导航共用同一条对齐线 */
.topbar, .brand, .find, .find-actions, .topbar-crawl, .toolbar, .rail, .drawer-head {
  display: flex;
  align-items: center;
}

.topbar { padding: 12px 16px 12px 0; }
.brand { flex: 0 0 var(--nav); padding-left: 16px; gap: 8px; }
.logo { flex: none; width: 36px; height: 36px; }
.brand-name { font-size: 19px; line-height: 24px; font-weight: 500; white-space: nowrap; }
.brand-sub { display: block; font-size: 12px; line-height: 16px; font-weight: 400; color: var(--muted); }

.find {
  width: min(52vw, 720px);
  height: 48px;
  min-width: 0;
  padding: 0 8px 0 16px;
  border-radius: 100px;
  gap: 16px;
  background: var(--soft);
  color: var(--muted);
}

.find:focus-within { outline: 2px solid var(--blue); background: var(--paper); }
.find input { flex: 1; min-width: 0; height: 100%; color: var(--ink); outline: none; font-size: 15px; }
.find input::placeholder { color: var(--muted); opacity: 1; }
.find input::-webkit-search-cancel-button { display: none; }
#find-status { font-size: 12px; white-space: nowrap; }
#find-status:empty { display: none; }

.topbar-crawl {
  flex: none;
  gap: 8px;
  padding-left: 16px;
  margin-left: auto;
  color: var(--muted);
  font-size: 13px;
}

#pending-details:not([hidden]) + #crawl-next { border-left: 1px solid var(--line); padding-left: 8px; }
.spinning { color: var(--blue); animation: spin 1s linear infinite; }
@keyframes spin { to { transform: rotate(360deg); } }

/* 筛选栏和通知列表分别滚动 */
.layout {
  flex: 1;
  min-height: 0;
  display: flex;
  padding: 0 16px 16px 0;
}

.sidebar {
  flex: 0 0 var(--nav);
  min-width: 0;
  padding: 8px 16px 8px 8px;
  overflow-x: hidden;
  overflow-y: auto;
  scrollbar-width: thin;
  transition: flex-basis .24s ease, padding .24s ease, opacity .18s ease;
}

.sidebar.collapsed {
  flex-basis: 0;
  padding-left: 0;
  padding-right: 0;
  opacity: 0;
  visibility: hidden;
  pointer-events: none;
  transition: flex-basis .24s ease, padding .24s ease, opacity .18s ease, visibility 0s linear .24s;
}

.sidebar-title {
  color: var(--muted);
  font-size: 13px;
  font-weight: 500;
  margin: 8px 16px;
}

.sidebar nav + nav { border-top: 1px solid var(--line); margin-top: 16px; padding-top: 8px; }
.rail-list { padding: 0; list-style: none; }
.rail {
  width: 100%;
  gap: 16px;
  border-radius: 100px;
  padding: 0 16px;
  height: 40px;
  color: var(--muted);
}

.rail-name, .site, .summary, .meta-value, .toolbar h1, #status {
  white-space: nowrap;
  text-overflow: ellipsis;
  overflow: hidden;
}

.rail-count { margin-left: auto; font-size: 13px; }
.rail[aria-current] { background: var(--active); font-weight: 600; color: var(--ink); }
.rail[aria-current] .icon { color: var(--blue); }
#tag-list .rail[aria-current] { background: var(--soft); color: var(--blue); }

.main {
  flex: 1;
  display: flex;
  flex-direction: column;
  min-width: 0;
  overflow: hidden;
  border-radius: 24px;
  background: var(--paper);
  border: 1px solid var(--line);
}

.toolbar { gap: 24px; padding: 16px 24px; border-bottom: 1px solid var(--line); }
.toolbar h1 { font-size: 22px; font-weight: 500; line-height: 32px; }
#status { font-size: 13px; color: var(--muted); }
.density {
  display: flex;
  margin-left: auto;
  border-radius: 100px;
  border: 1px solid var(--line);
  overflow: hidden;
  flex: none;
}
.density button { width: 48px; height: 32px; border-radius: 0; }
.density button + button { border-left: 1px solid var(--line); }
.density button[aria-pressed=true] { background: var(--active); color: var(--blue); }
.results { overflow-y: auto; flex: 1; scrollbar-width: thin; }

/* 首行对齐来源、标题和发布日期 */
.card {
  position: relative;
  background: var(--paper);
  display: grid;
  grid-template-columns: 96px minmax(0, 1fr) 128px;
  gap: 16px;
  align-items: start;
  padding: 16px 24px;
  border-bottom: 1px solid var(--line);
  cursor: pointer;
}

/* hover 只在底色上叠一层，保留新条目和已读条目的底色。 */
.card:hover { background-image: linear-gradient(var(--row-hover), var(--row-hover)); }

/* 已读优先于今日新增，提醒条独立显示，不占用内容宽度。 */
.is-new { background: var(--new-bg); }
.is-read { background: var(--bg); }
.card.found { background: var(--active); }
.is-due::before {
  content: "";
  position: absolute;
  inset: 0 auto 0 0;
  width: 4px;
  background: var(--danger);
}

.source, .headline, .tags, .meta, .meta-row, .published, .countdown, .marker, .drawer-link {
  display: flex;
  align-items: center;
  gap: 8px;
}

.source, .published, .headline { min-height: 24px; }
.headline { align-items: baseline; }
.source, .card-title { font-weight: 600; }
.marker { position: relative; flex: none; width: 20px; justify-content: center; }
.is-due .marker.new::before { position: absolute; top: -2px; right: -2px; }
.marker.new::before {
  content: "";
  width: 8px;
  height: 8px;
  border-radius: 50%;
  background: var(--blue);
}

.is-due .marker, .is-due .countdown { color: var(--danger); }
.card-title { min-width: 0; font-size: 15px; line-height: 24px; overflow-wrap: anywhere; }
.is-read .source, .is-read .card-title { font-weight: 400; }

.tags { flex-wrap: wrap; }
.headline .tags { flex-shrink: 0; max-width: 32%; }
.tag {
  color: var(--muted);
  background: var(--soft);
  font-size: 12px;
  line-height: 20px;
  padding: 0 8px;
  border-radius: 6px;
  overflow-wrap: anywhere;
}

.summary, .meta, .info { color: var(--muted); font-size: 13px; }
.summary { line-height: 24px; }
.meta { margin-top: 8px; gap: 24px; }
.meta-row { min-width: 0; }
.meta .icon, .published .icon, .countdown .icon { stroke-width: 1.5; }
.info { display: grid; justify-items: end; gap: 8px; white-space: nowrap; }
.countdown { font-size: 12px; }
.urgent { color: var(--blue); font-weight: 500; }

.compact .card { padding-block: 8px; }
@media (min-width: 1152px) {
  .compact .card { grid-template-columns: 96px minmax(0, 1fr) 216px; }
  .compact .info { display: flex; flex-direction: row-reverse; gap: 16px; }
  .compact .published { min-width: 108px; justify-content: flex-end; }
  .compact .countdown { gap: 4px; }
}
.compact .meta, .compact .summary { display: none; }
)nc_asset"
        R"nc_asset(.compact .card-title { white-space: nowrap; text-overflow: ellipsis; overflow: hidden; }

.empty { text-align: center; margin: 64px 24px; color: var(--muted); overflow-wrap: anywhere; }
.noscript { position: fixed; inset: auto 16px 24px; background: var(--paper); color: var(--danger); }

.skeleton { pointer-events: none; row-gap: 8px; }
.sk { height: 16px; border-radius: 8px; background: var(--soft); }
.sk-tag { width: 75%; }
.sk-title { width: 65%; }
.sk-line.short { grid-column: 2; width: 90%; }

/* 抽屉保留完整摘要和原始时间 */
.overlay, .drawer { position: fixed; inset: 0; }
.overlay {
  background: rgb(20 30 48 / 28%);
  opacity: 0;
  pointer-events: none;
  transition: opacity .18s ease;
}
.overlay.show { opacity: 1; pointer-events: auto; }
.drawer {
  left: auto;
  display: flex;
  flex-direction: column;
  width: min(480px, 94vw);
  background: var(--paper);
  border-radius: 24px 0 0 24px;
  visibility: hidden;
  transform: translateX(100%);
  transition: transform .22s ease, visibility 0s .22s;
}

.drawer.open { visibility: visible; transform: none; transition-delay: 0s; }
.drawer-head {
  justify-content: space-between;
  padding: 8px 16px 8px 24px;
  border-bottom: 1px solid var(--line);
  font-size: 16px;
}

.drawer-body {
  display: flex;
  flex-direction: column;
  gap: 16px;
  padding: 24px;
  overflow-y: auto;
  overflow-wrap: anywhere;
}
.drawer-title { font-size: 21px; font-weight: 500; }
.drawer-meta, .drawer-note, .drawer-confidence, .drawer-label, .field-list dt {
  color: var(--muted);
  font-size: 13px;
}
.drawer-section { padding-top: 16px; border-top: 1px solid var(--line); }
.drawer-label { margin-bottom: 8px; font-weight: 600; }
.drawer-summary { line-height: 1.8; white-space: pre-wrap; }
.field-list { display: grid; grid-template-columns: 80px 1fr; gap: 8px; }
.drawer-link {
  align-self: flex-start;
  border-radius: 100px;
  background: var(--blue);
  color: var(--on-blue);
  text-decoration: none;
  padding: 12px 24px;
}
.drawer-link:focus-visible { outline-offset: 3px; }

/* 窄屏将两组筛选改为可横向滚动的行 */
@media (max-width: 1000px) {
  .layout { flex-direction: column; padding: 0 16px 16px; }
  .sidebar {
    flex: none;
    max-height: 240px;
    padding: 0 0 8px;
    transition: max-height .24s ease, padding .24s ease, opacity .18s ease;
  }
  .sidebar.collapsed {
    flex-basis: auto;
    max-height: 0;
    padding-top: 0;
    padding-bottom: 0;
    transition: max-height .24s ease, padding .24s ease, opacity .18s ease, visibility 0s linear .24s;
  }
  .sidebar nav { display: flex; align-items: center; }
  .sidebar nav + nav { border: 0; margin: 0; padding: 0; }
  .sidebar-title { flex: none; margin: 0 16px 0 8px; }
  .rail-list { display: flex; overflow-x: auto; scrollbar-width: none; }
  .rail { height: 36px; gap: 8px; }
  .rail-name { overflow: visible; }
  .rail .icon { display: none; }
}

@media (max-width: 860px) {
  .topbar { flex-wrap: wrap; padding: 8px 16px; gap: 8px; }
  .brand { flex: auto; padding: 0; }
  .brand-sub { display: none; }
  .find { order: 3; width: 100%; height: 40px; gap: 8px; }
  .topbar-crawl { padding: 0; }
  .card { padding-inline: 16px; gap: 8px; grid-template-columns: 88px minmax(0, 1fr) 112px; }
  .toolbar { padding: 16px; gap: 16px; }
}

@media (max-width: 680px) {
  .topbar { padding: 8px; gap: 8px 0; }
  .brand { gap: 4px; }
  .logo { width: 24px; height: 24px; }
  .brand-name { font-size: 16px; }
  .topbar-crawl { display: grid; grid-template-columns: auto 40px; font-size: 12px; gap: 0; text-align: right; }
  .topbar-crawl span { grid-column: 1; }
  #refresh { grid-column: 2; grid-row: 1 / 3; }
  #pending-details:not([hidden]) + #crawl-next { border: 0; padding: 0; }
  .layout { padding: 0 8px 8px; }
  .rail { padding: 0 12px; font-size: 13px; }
  .sidebar-title { margin-right: 8px; }
  .toolbar { display: grid; grid-template-columns: minmax(0, 1fr) auto; gap: 0 8px; padding-block: 8px; }
  .toolbar h1 { font-size: 18px; line-height: 28px; }
  .density { grid-column: 2; grid-row: 1 / 3; }
  .density button { width: 40px; }
  #status { font-size: 12px; }
  .card { grid-template-columns: auto 1fr auto; gap: 4px 8px; padding-block: 12px; }
  .content { grid-column: 1 / -1; grid-row: 2; min-width: 0; }
  .source, .info { font-size: 12px; font-weight: 400; color: var(--muted); }
  .info { display: contents; }
  .published { grid-column: 3; grid-row: 1; gap: 4px; }
  .countdown { grid-column: 2; grid-row: 1; align-self: center; gap: 4px; }
  .marker:empty:not(.new) { display: none; }
  .marker.new:empty { width: 8px; }
  .headline .tags { max-width: 30%; }
  .meta { gap: 8px; margin-top: 4px; font-size: 12px; }
  .meta-row { gap: 4px; }
  .drawer-body { padding: 16px; }
  .skeleton { grid-template-columns: 1fr 2fr 1fr; }
  .sk-line.short { grid-column: 1 / -1; }
}

@media (max-width: 370px) {
  .brand-name { font-size: 14px; }
  .find { gap: 4px; }
  .brand .logo, .countdown .icon { display: none; }
  .find-actions .icon-button { width: 32px; }
}

@media (max-height: 540px) and (max-width: 1000px) {
  .topbar { padding-block: 4px; }
  .sidebar { max-height: 80px; }
  .toolbar { padding-block: 4px; }
}

@media (prefers-reduced-motion: reduce) {
  .spinning { animation: none; }
  .overlay, .drawer { transition: none; }
  .sidebar, .sidebar.collapsed { transition: none; }
}
)nc_asset";
}

const char* app_js() {
    return R"nc_asset((function () {
  'use strict';

  var cardsEl = document.getElementById('cards');
  var statusEl = document.getElementById('status');
  var railListEl = document.getElementById('rail-list');
  var tagListEl = document.getElementById('tag-list');
  var emptyEl = document.getElementById('empty');
  var pendingEl = document.getElementById('pending-details');
  var crawlNextEl = document.getElementById('crawl-next');
  var crawlIconEl = document.getElementById('crawl-icon');
  var drawerEl = document.getElementById('drawer');
  var overlayEl = document.getElementById('overlay');
  var drawerBodyEl = document.getElementById('drawer-body');
  var drawerCloseEl = document.getElementById('drawer-close');

  var menu = document.getElementById('menu');
  var filters = document.getElementById('filters');
  var query = document.getElementById('query');
  var normal = document.getElementById('normal');
  var dense = document.getElementById('dense');
  var currentRail = 'all';
  var currentTag = 'all';
  var tagNames = {};
  var itemsById = {};
  var requestSeq = 0;
  var lastFocused = null;

  function pad2(n) {
    return n < 10 ? '0' + n : String(n);
  }

  function formatClock(unixSeconds) {
    var d = new Date(unixSeconds * 1000);
    return pad2(d.getHours()) + ':' + pad2(d.getMinutes());
  }

  function formatDateTime(unixSeconds) {
    var d = new Date(unixSeconds * 1000);
    return d.getFullYear() + '-' + pad2(d.getMonth() + 1) + '-' + pad2(d.getDate()) + ' ' +
      pad2(d.getHours()) + ':' + pad2(d.getMinutes());
  }

  function clear(node) {
    while (node.firstChild) {
      node.removeChild(node.firstChild);
    }
  }

  function makeEl(tag, className, text) {
    var el = document.createElement(tag);
    if (className) el.className = className;
    if (text !== undefined) el.textContent = text;
    return el;
  }

  function safeHttpUrl(url) {
    return /^https?:\/\//i.test(url || '') ? url : '';
  }

  function icon(name, label) {
    var svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
    var use = document.createElementNS(svg.namespaceURI, 'use');
    use.setAttribute('href', '#i-' + name);
    svg.setAttribute('class', 'icon');
    if (label) {
      svg.setAttribute('role', 'img');
      svg.setAttribute('aria-label', label);
    } else {
      svg.setAttribute('aria-hidden', 'true');
    }
    svg.appendChild(use);
    return svg;
  }

  function renderTopbar(data) {
    pendingEl.hidden = !(data.pending_details > 0);
    if (data.pending_details > 0) {
      pendingEl.textContent = '待补全 ' + data.pending_details;
    }
    crawlNextEl.hidden = !data.crawling && !(data.next_crawl_at > 0);
    crawlIconEl.classList.toggle('spinning', !!data.crawling);
    if (data.crawling) {
      crawlNextEl.textContent = '抓取中…';
    } else if (data.next_crawl_at > 0) {
      crawlNextEl.textContent = '下次抓取 ' + formatClock(data.next_crawl_at);
    } else {
      crawlNextEl.textContent = '';
    }
  }

  var railIcons = {
    all: 'inbox', 'jwc/jwxx': 'book', 'jwc/xjgl': 'profile', 'xsc/tzgg': 'news'
  };
  var topics = ['course', 'exam', 'lecture', 'contest', 'recommend', 'award', 'training'];

  function renderRails(container, entries, activeKey, onPick) {
    var restoreFocus = container.contains(document.activeElement);
    clear(container);
    (Array.isArray(entries) ? entries : []).forEach(function (entry) {
      var li = document.createElement('li');
      var button = document.createElement('button');
      button.type = 'button';
      button.className = 'rail';
      if (entry.key === activeKey) button.setAttribute('aria-current', 'true');
      var name = entry.name || entry.key;
      var glyph = railIcons[entry.key] || 'news';
      if (container === tagListEl) {
        glyph = entry.key === 'all' ? 'topics' : topics.includes(entry.key) ? entry.key : 'other';
        if (entry.key === 'all') name = '全部主题';
      } else if (entry.key === 'all') {
        name = '全部通知';
      }
      button.appendChild(icon(glyph));
      button.appendChild(makeEl('span', 'rail-name', name));
      button.appendChild(makeEl('span', 'rail-count', String(entry.count)));
      button.addEventListener('click', function () {
        onPick(entry.key);
      });
      li.appendChild(button);
      container.appendChild(li);
    });
    var active = container.querySelector('[aria-current]');
    if (active && restoreFocus) active.focus({ preventScroll: true });
    if (active && (restoreFocus || container.scrollWidth > container.clientWidth)) {
      active.scrollIntoView({ block: 'nearest', inline: 'nearest' });
    }
  }

  function render(data) {
    var items = Array.isArray(data.items) ? data.items : [];
    var tagRails = Array.isArray(data.tag_rails) ? data.tag_rails : [];
    itemsById = {};
    items.forEach(function (item) {
      itemsById[item.id] = item;
    });
    tagRails.forEach(function (entry) {
      if (entry && entry.key && entry.key !== 'all') {
        tagNames[entry.key] = entry.name || entry.key;
      }
    });

    statusEl.textContent = data.status || '';
    renderTopbar(data);
    renderRails(railListEl, data.rails, currentRail, function (key) {
      currentRail = key;
      load();
    });
    renderRails(tagListEl, tagRails, currentTag, function (key) {
      currentTag = key;
      load();
    });
    var selected = railListEl.querySelector('[aria-current] .rail-name');
    var heading = selected ? selected.textContent : '全部通知';
    if (currentTag !== 'all') heading += ' · ' + (tagNames[currentTag] || currentTag);
    document.getElementById('heading').textContent = heading;
    renderCards(items);
    cardsEl.parentElement.scrollTop = 0;
    locate(0);
  }

  function buildMeta(glyph, label, value) {
    var row = makeEl('span', 'meta-row');
    row.appendChild(icon(glyph, label));
    row.appendChild(makeEl('span', 'meta-value', value));
    return row;
  }

  function buildTags(item) {
    var tags = makeEl('div', 'tags');
    (Array.isArray(item.tags) ? item.tags : []).forEach(function (key) {
      tags.appendChild(makeEl('span', 'tag', tagNames[key] || key));
    });
    return tags;
  }

  function buildCard(item) {
    var card = makeEl('article', 'card');
    card.tabIndex = 0;
    card.setAttribute('role', 'button');
    card.setAttribute('aria-haspopup', 'dialog');
    if (item.is_new) card.classList.add('is-new');
    if (item.state === 1) card.classList.add('is-read');
    if (item.reminder_due) card.classList.add('is-due');

    var source = makeEl('div', 'source');
    var marker = makeEl('span', 'marker');
    if (item.reminder_due) {
      marker.appendChild(icon('bell', '提醒到期'));
      marker.title = '提醒到期';
    }
    if (item.is_new && item.state !== 1) {
      marker.classList.add('new');
      marker.title = item.reminder_due ? '今日新增，提醒到期' : '今日新增';
      marker.setAttribute('role', 'img');
      marker.setAttribute('aria-label', marker.title);
    }
    source.appendChild(marker);
    source.appendChild(makeEl('span', 'site', item.site_name || ''));
    card.appendChild(source);

    var content = makeEl('div', 'content');
    var headline = makeEl('div', 'headline');
    headline.appendChild(makeEl('h3', 'card-title', item.title || ''));
    var tags = buildTags(item);
    if (item.detail_status === 3 && !/pdf/i.test(item.title)) {
      tags.appendChild(makeEl('span', 'tag', /\.pdf(?:$|[?#])/i.test(item.url) ? 'PDF' : '仅原文'));
    }
    if (tags.firstChild) headline.appendChild(tags);
    content.appendChild(headline);
    if (item.summary) content.appendChild(makeEl('p', 'summary', item.summary));

    var fields = item.card || {};
    if (fields.time || fields.place) {
      var meta = makeEl('div', 'meta');
      if (fields.time) meta.appendChild(buildMeta('calendar', '时间', fields.time));
      if (fields.place) meta.appendChild(buildMeta('pin', '地点', fields.place));
)nc_asset"
        R"nc_asset(      content.appendChild(meta);
    }
    card.appendChild(content);

    var info = makeEl('div', 'info');
    var published = makeEl('div', 'published');
    if (item.has_attachment) published.appendChild(icon('clip', '有附件'));
    if (item.published_at) published.appendChild(makeEl('time', '', item.published_at));
    info.appendChild(published);
    if (fields.deadline) {
      var days = Number(item.days_left) || 0;
      var remaining = days < 0 ? '已过 ' + (-days) + ' 天' :
        days === 0 ? '今天截止' : '还剩 ' + days + ' 天';
      var countdown = makeEl('span', 'countdown', remaining);
      countdown.title = '截止日期 ' + fields.deadline;
      if (days >= 0 && days <= 3) countdown.classList.add('urgent');
      countdown.prepend(icon('clock'));
      info.appendChild(countdown);
    }
    card.appendChild(info);

    function open() {
      openDrawer(item.id);
    }
    card.addEventListener('click', open);
    card.addEventListener('keydown', function (event) {
      if (event.key === 'Enter' || event.key === ' ') {
        event.preventDefault();
        open();
      }
    });
    return card;
  }

  function renderCards(items) {
    clear(cardsEl);
    cardsEl.setAttribute('aria-busy', 'false');
    if (!items.length) {
      emptyEl.textContent = '这个分类下还没有通知。';
      emptyEl.hidden = false;
      return;
    }
    emptyEl.hidden = true;
    var fragment = document.createDocumentFragment();
    items.forEach(function (item) {
      fragment.appendChild(buildCard(item));
    });
    cardsEl.appendChild(fragment);
  }

  function addDrawerSection(label, child) {
    var section = makeEl('section', 'drawer-section', undefined);
    section.appendChild(makeEl('h3', 'drawer-label', label));
    section.appendChild(child);
    drawerBodyEl.appendChild(section);
  }

  function renderDrawer(item) {
    clear(drawerBodyEl);
    drawerBodyEl.appendChild(makeEl('h2', 'drawer-title', item.title || ''));

    var metaParts = [];
    if (item.site_name) metaParts.push(item.site_name);
    if (item.published_at) metaParts.push(item.published_at);
    if (item.remind_at > 0) {
      metaParts.push('提醒 ' + formatDateTime(item.remind_at) + (item.reminder_due ? '（已到期）' : ''));
    }
    if (metaParts.length) {
      drawerBodyEl.appendChild(makeEl('p', 'drawer-meta', metaParts.join(' · ')));
    }

    if (Array.isArray(item.tags) && item.tags.length) {
      drawerBodyEl.appendChild(buildTags(item));
    }

    if (item.summary) {
      addDrawerSection('摘要', makeEl('p', 'drawer-summary', item.summary));
    }

    var cardData = item.card || {};
    var rows = [
      ['时间', cardData.time],
      ['地点', cardData.place],
      ['主办 / 主讲', cardData.host],
      ['截止', cardData.deadline]
    ];
    var hasFields = false;
    rows.forEach(function (row) {
      if (row[1]) hasFields = true;
    });
    if (hasFields) {
      var dl = document.createElement('dl');
      dl.className = 'field-list';
      rows.forEach(function (row) {
        if (!row[1]) return;
        dl.appendChild(makeEl('dt', '', row[0]));
        dl.appendChild(makeEl('dd', '', row[1]));
      });
      addDrawerSection('通知要点', dl);
    }

    if (item.detail_status === 0) {
      drawerBodyEl.appendChild(makeEl('p', 'drawer-note', '正文待补全，摘要和字段还没有。'));
    } else if (item.detail_status === 2) {
      drawerBodyEl.appendChild(makeEl('p', 'drawer-note', '详情页抓取失败，摘要和字段可能不完整。'));
    } else if (item.detail_status === 3) {
      drawerBodyEl.appendChild(makeEl('p', 'drawer-note', '这个页面不抓正文（PDF 或外链），只保留标题和链接。'));
    }

    if (item.confidence > 0 || item.detail_status === 1) {
      addDrawerSection('字段置信度', makeEl('p', 'drawer-confidence', (Number(item.confidence) || 0) + ' / 100'));
    }

    var url = safeHttpUrl(item.url);
    if (url) {
      var link = makeEl('a', 'drawer-link', '打开原文');
      link.appendChild(icon('external'));
      link.href = url;
      link.target = '_blank';
      link.rel = 'noopener noreferrer';
      drawerBodyEl.appendChild(link);
    }
  }

  function openDrawer(id) {
    var item = itemsById[id];
    if (!item) return;
    lastFocused = document.activeElement;
    renderDrawer(item);
    drawerBodyEl.scrollTop = 0;
    document.querySelector('.layout').inert = true;
    document.querySelector('.topbar').inert = true;
    drawerEl.classList.add('open');
    drawerEl.setAttribute('aria-hidden', 'false');
    overlayEl.classList.add('show');
    overlayEl.setAttribute('aria-hidden', 'false');
    drawerCloseEl.focus();
  }

  function closeDrawer() {
    document.querySelector('.layout').inert = false;
    document.querySelector('.topbar').inert = false;
    drawerEl.classList.remove('open');
    if (lastFocused && lastFocused.isConnected) lastFocused.focus();
    else document.getElementById('refresh').focus();
    drawerEl.setAttribute('aria-hidden', 'true');
    overlayEl.classList.remove('show');
    overlayEl.setAttribute('aria-hidden', 'true');
    lastFocused = null;
  }

  function showError(error) {
    clear(cardsEl);
    cardsEl.setAttribute('aria-busy', 'false');
    emptyEl.textContent = '加载失败：' + (error && error.message ? error.message : '未知错误');
    emptyEl.hidden = false;
    statusEl.textContent = '加载失败';
    crawlNextEl.textContent = '';
    pendingEl.hidden = true;
    crawlNextEl.hidden = true;
    crawlIconEl.classList.remove('spinning');
    document.getElementById('find-status').textContent = '';
  }

  function load() {
    var seq = ++requestSeq;
    cardsEl.setAttribute('aria-busy', 'true');
    var url = '/api/items?rail=' + encodeURIComponent(currentRail) +
      '&tag=' + encodeURIComponent(currentTag);
    fetch(url, { headers: { Accept: 'application/json' } })
      .then(function (response) {
        if (!response.ok) throw new Error('HTTP ' + response.status);
        return response.json();
      })
      .then(function (data) {
        if (seq !== requestSeq) return;
        if (!data || data.ok !== true) throw new Error('接口返回失败');
        render(data);
      })
      .catch(function (error) {
        if (seq !== requestSeq) return;
        showError(error);
      });
  }

  // 查找只移动高亮位置，保留服务端返回的顺序和计数。
  function locate(step) {
    var term = query.value.trim().toLowerCase();
    var found = cardsEl.querySelector('.found');
    if (found) found.classList.remove('found');
    document.querySelector('.find-actions').hidden = !query.value;
    var status = document.getElementById('find-status');
    status.textContent = '';
    if (!term || cardsEl.getAttribute('aria-busy') === 'true') return;
    var cards = Array.from(cardsEl.children);
    var start = step && found ? cards.indexOf(found) + step : 0;
    for (var i = 0; i < cards.length; i++) {
      var index = (start + i * (step || 1) + cards.length) % cards.length;
      var card = cards[index];
      if (card.textContent.toLowerCase().includes(term)) {
        card.classList.add('found');
        card.scrollIntoView({ block: 'nearest' });
        return;
      }
    }
    status.textContent = '未找到';
  }

  query.addEventListener('input', function () { locate(0); });
  document.getElementById('find').addEventListener('submit', function (event) {
    event.preventDefault();
    locate(1);
  });
  document.getElementById('previous').addEventListener('click', function () { locate(-1); });
  document.getElementById('clear').addEventListener('click', function () {
    query.value = '';
    locate(0);
    query.focus();
  });
  document.getElementById('refresh').addEventListener('click', load);
  menu.addEventListener('click', function () {
    var collapsed = filters.classList.toggle('collapsed');
    filters.inert = collapsed;
)nc_asset"
        R"nc_asset(    filters.setAttribute('aria-hidden', String(collapsed));
    menu.setAttribute('aria-expanded', String(!collapsed));
  });

  function setDensity(compact) {
    cardsEl.classList.toggle('compact', compact);
    normal.setAttribute('aria-pressed', String(!compact));
    dense.setAttribute('aria-pressed', String(compact));
    locate(0);
  }

  normal.addEventListener('click', function () { setDensity(false); });
  dense.addEventListener('click', function () { setDensity(true); });
  drawerCloseEl.addEventListener('click', closeDrawer);
  overlayEl.addEventListener('click', closeDrawer);
  document.addEventListener('keydown', function (event) {
    if (event.key === 'Escape' && drawerEl.classList.contains('open')) {
      closeDrawer();
    }
  });

  load();
})();
)nc_asset";
}

const char* mock_items() {
    return R"nc_asset({
  "ok": true,
  "rail": "all",
  "tag": "all",
  "status": "今天 +2 · 未读 4 · 待提醒 1",
  "crawling": false,
  "pending_details": 1,
  "next_crawl_at": 1797602700,
  "rails": [
    {
      "key": "all",
      "name": "全部",
      "count": 6
    },
    {
      "key": "jwc/jwxx",
      "name": "教务处·教务信息",
      "count": 3
    },
    {
      "key": "jwc/xjgl",
      "name": "教务处·学籍管理",
      "count": 1
    },
    {
      "key": "xsc/tzgg",
      "name": "学生处·通知公告",
      "count": 2
    }
  ],
  "tag_rails": [
    {
      "key": "all",
      "name": "全部",
      "count": 6
    },
    {
      "key": "course",
      "name": "选课",
      "count": 1
    },
    {
      "key": "exam",
      "name": "考试",
      "count": 1
    },
    {
      "key": "lecture",
      "name": "讲座",
      "count": 1
    },
    {
      "key": "contest",
      "name": "竞赛",
      "count": 0
    },
    {
      "key": "recommend",
      "name": "推免",
      "count": 0
    },
    {
      "key": "award",
      "name": "奖助",
      "count": 1
    },
    {
      "key": "training",
      "name": "培养",
      "count": 0
    },
    {
      "key": "other",
      "name": "其他",
      "count": 0
    }
  ],
  "items": [
    {
      "id": 102,
      "title": "关于2026-2027学年秋季学期高阶外语期末考试安排的通知",
      "url": "https://jwc.seu.edu.cn/2026/1027/c21678a587732/page.htm",
      "site": "jwc",
      "channel": "jwxx",
      "site_name": "教务处",
      "published_at": "2026-10-27",
      "is_new": false,
      "tags": [
        "exam"
      ],
      "card": {
        "time": "12-28 09:00",
        "place": "九龙湖校区 教一-101",
        "host": "教务处",
        "deadline": "2026-12-19"
      },
      "confidence": 92,
      "summary": "2026-2027学年秋季学期高阶外语期末考试安排已确定，请同学们按考试时间提前到达考场，携带学生证和校园卡。具体安排见附件。",
      "has_attachment": true,
      "detail_status": 1,
      "state": 2,
      "remind_at": 1797555600,
      "days_left": 1,
      "reminder_due": true
    },
    {
      "id": 101,
      "title": "2026-2027学年秋季学期大三、大四年级“形势与政策”线上课程开课公告",
      "url": "https://jwc.seu.edu.cn/2026/1030/c21678a588177/page.htm",
      "site": "jwc",
      "channel": "jwxx",
      "site_name": "教务处",
      "published_at": "2026-10-30",
      "is_new": true,
      "tags": [
        "course"
      ],
      "card": {
        "time": "12-21 14:00",
        "place": "九龙湖校区 J1-101",
        "host": "教务处",
        "deadline": "2026-12-21"
      },
      "confidence": 88,
      "summary": "2026-2027学年秋季学期大三、大四年级“形势与政策”线上课程即将开课，请选课学生按通知要求完成线上学习与考核。具体安排见附件。",
      "has_attachment": true,
      "detail_status": 1,
      "state": 0,
      "remind_at": 0,
      "days_left": 3,
      "reminder_due": false
    },
    {
      "id": 104,
      "title": "学术报告：大模型时代的软件工程方法",
      "url": "https://jwc.seu.edu.cn/2026/1022/c21678a588500/page.htm",
      "site": "jwc",
      "channel": "jwxx",
      "site_name": "教务处",
      "published_at": "2026-10-22",
      "is_new": true,
      "tags": [
        "lecture"
      ],
      "card": {
        "time": "12-19 15:30",
        "place": "九龙湖校区 图书馆报告厅",
        "host": "张明教授",
        "deadline": ""
      },
      "confidence": 76,
      "summary": "报告将结合大模型在需求分析、代码生成和测试中的应用，讨论软件工程方法的变化与挑战，欢迎感兴趣的师生参加。",
      "has_attachment": false,
      "detail_status": 1,
      "state": 0,
      "remind_at": 0,
      "days_left": 0,
      "reminder_due": false
    },
    {
      "id": 103,
      "title": "关于做好2026级新生学籍注册结果查询工作的通知",
      "url": "https://jwc.seu.edu.cn/2026/1013/c21679a585911/page.htm",
      "site": "jwc",
      "channel": "xjgl",
      "site_name": "教务处",
      "published_at": "2026-10-13",
      "is_new": false,
      "tags": [],
      "card": {
        "time": "",
        "place": "",
        "host": "",
        "deadline": ""
      },
      "confidence": 0,
      "summary": "",
      "has_attachment": false,
      "detail_status": 0,
      "state": 0,
      "remind_at": 0,
      "days_left": 0,
      "reminder_due": false
    },
    {
      "id": 105,
      "title": "关于公布2026年国家奖学金评审结果的公示（PDF）",
      "url": "https://xsc.seu.edu.cn/2026/1008/c64952a586600/page.htm",
      "site": "xsc",
      "channel": "tzgg",
      "site_name": "学生处",
      "published_at": "2026-10-08",
      "is_new": false,
      "tags": [],
      "card": {
        "time": "",
        "place": "",
        "host": "",
        "deadline": ""
      },
      "confidence": 0,
      "summary": "",
      "has_attachment": true,
      "detail_status": 3,
      "state": 0,
      "remind_at": 0,
      "days_left": 0,
      "reminder_due": false
    },
    {
      "id": 106,
      "title": "关于2026年宝钢奖学金评选工作的通知",
      "url": "https://xsc.seu.edu.cn/2026/0930/c64952a586100/page.htm",
      "site": "xsc",
      "channel": "tzgg",
      "site_name": "学生处",
      "published_at": "2026-09-30",
      "is_new": false,
      "tags": [
        "award"
      ],
      "card": {
        "time": "12-10 17:00",
        "place": "九龙湖校区 行政楼 201",
        "host": "学生处",
        "deadline": "2026-12-10"
      },
      "confidence": 84,
      "summary": "2026年宝钢奖学金评选工作现已启动，请符合条件的同学于截止日期前将申请材料提交至学院学生工作办公室。",
      "has_attachment": false,
      "detail_status": 1,
      "state": 1,
      "remind_at": 0,
      "days_left": -8,
      "reminder_due": false
    }
  ]
}
)nc_asset";
}

}  // namespace assets
}  // namespace web
}  // namespace nc
