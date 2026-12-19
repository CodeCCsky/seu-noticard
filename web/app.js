(function () {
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
      content.appendChild(meta);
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
    filters.setAttribute('aria-hidden', String(collapsed));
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
