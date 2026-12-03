/* @ds-bundle: {"format":4,"namespace":"Autopot","components":[{"name":"Icon"},{"name":"StatusChip"},{"name":"Button"},{"name":"MetricTile"},{"name":"AlertBanner"},{"name":"MoistureCard"},{"name":"TrendCard"},{"name":"NavBar"},{"name":"SettingsGroup"},{"name":"SettingsRow"},{"name":"SegmentedControl"},{"name":"Switch"},{"name":"Slider"},{"name":"NumberField"}]} */
(function () {
  var R = window.React, h = R.createElement;
  function cx() { return Array.prototype.filter.call(arguments, Boolean).join(' '); }

  var PATHS = {
    droplet: '<path d="M12 22a7 7 0 0 0 7-7c0-2-1-3.9-3-5.5s-3.5-4-4-6.5c-.5 2.5-2 4.9-4 6.5C6 11.1 5 13 5 15a7 7 0 0 0 7 7z"/>',
    sun: '<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M6.34 17.66l-1.41 1.41M19.07 4.93l-1.41 1.41"/>',
    moon: '<path d="M12 3a6 6 0 0 0 9 9 9 9 0 1 1-9-9Z"/>',
    dashboard: '<rect width="7" height="9" x="3" y="3" rx="1"/><rect width="7" height="5" x="14" y="3" rx="1"/><rect width="7" height="9" x="14" y="12" rx="1"/><rect width="7" height="5" x="3" y="16" rx="1"/>',
    chart: '<path d="M3 3v18h18"/><path d="m19 9-5 5-4-4-3 3"/>',
    settings: '<path d="M21 4h-7M10 4H3M21 12h-9M8 12H3M21 20h-5M12 20H3M14 2v4M8 10v4M16 18v4"/>',
    wifi: '<path d="M12 20h.01M2 8.82a15 15 0 0 1 20 0M5 12.86a10 10 0 0 1 14 0M8.5 16.43a5 5 0 0 1 7 0"/>',
    'wifi-off': '<path d="M12 20h.01M8.5 16.43a5 5 0 0 1 7 0M2 8.82a15 15 0 0 1 4.17-2.65M10.66 5c4.01-.36 8.14.9 11.34 3.76M16.85 11.25a10 10 0 0 1 2.22 1.68M5 12.86a10 10 0 0 1 5.17-2.69M2 2l20 20"/>',
    alert: '<path d="m21.73 18-8-14a2 2 0 0 0-3.48 0l-8 14A2 2 0 0 0 4 21h16a2 2 0 0 0 1.73-3"/><path d="M12 9v4M12 17h.01"/>',
    wind: '<path d="M17.7 7.7a2.5 2.5 0 1 1 1.8 4.3H2M9.6 4.6A2 2 0 1 1 11 8H2M12.6 19.4A2 2 0 1 0 14 16H2"/>',
    clock: '<circle cx="12" cy="12" r="10"/><path d="M12 6v6l4 2"/>',
    flask: '<path d="M10 2v7.31M14 9.3V2M8.5 2h7M14 9.3a6.5 6.5 0 1 1-4 0M5.52 16h12.96"/>',
    tank: '<path d="M5 3h14l-1.5 17a1 1 0 0 1-1 1h-9a1 1 0 0 1-1-1Z"/><path d="M6 10h12"/>',
    chevron: '<path d="m9 18 6-6-6-6"/>',
    sprout: '<path d="M7 20h10"/><path d="M10 20c5.5-2.5.8-6.4 3-10"/><path d="M9.5 9.4c1.1.8 1.8 2.2 2.3 3.7-2 .4-3.5.4-4.8-.3-1.2-.6-2.3-1.9-3-4.2 2.8-.5 4.4 0 5.5.8z"/><path d="M14.1 6a7 7 0 0 0-1.1 4c1.9-.1 3.3-.6 4.3-1.4 1-1 1.6-2.3 1.7-4.6-2.7.1-4 1-4.9 2z"/>',
    bluetooth: '<path d="m7 7 10 10-5 5V2l5 5L7 17"/>'
  };

  function Icon(p) {
    var s = p.size || 24;
    return h('svg', {
      className: cx('ap-icon', p.className), width: s, height: s, viewBox: '0 0 24 24', fill: 'none',
      stroke: 'currentColor', strokeWidth: 2, strokeLinecap: 'round', strokeLinejoin: 'round', 'aria-hidden': 'true',
      dangerouslySetInnerHTML: { __html: PATHS[p.name] || '' }
    });
  }

  var CHIP = { ok: 'Healthy', watering: 'Watering', alarm: 'Tank empty', sim: 'Simulation', offline: 'Offline' };
  function StatusChip(p) {
    var st = p.state || 'ok';
    return h('span', { className: 'ap-chip ap-chip-' + st }, h('span', { className: 'ap-chip-dot' }), p.children || CHIP[st]);
  }

  function Button(p) {
    return h('button', {
      type: 'button', className: cx('ap-btn', 'ap-btn-' + (p.variant || 'primary'), p.block && 'ap-btn-block'),
      disabled: p.disabled, onClick: p.onClick
    }, p.icon ? h(Icon, { name: p.icon, size: 20 }) : null, h('span', null, p.children));
  }

  function MetricTile(p) {
    return h('div', { className: 'ap-tile' },
      h('div', { className: 'ap-tile-top' },
        h('span', { className: 'ap-bubble ap-tone-' + (p.tone || 'leaf') }, h(Icon, { name: p.icon || 'sprout', size: 18 })),
        h('span', { className: 'ap-label' }, p.label)),
      h('div', { className: 'ap-tile-value' }, p.value),
      p.caption ? h('div', { className: 'ap-caption' }, p.caption) : null);
  }

  function AlertBanner(p) {
    return h('div', { className: 'ap-banner ap-banner-' + (p.kind || 'danger'), role: 'alert' },
      h(Icon, { name: 'alert', size: 22 }),
      h('div', { className: 'ap-banner-text' }, h('div', { className: 'ap-banner-title' }, p.title), h('div', { className: 'ap-banner-body' }, p.children)));
  }

  function MoistureCard(p) {
    var v = Math.max(0, Math.min(100, p.value || 0)), thr = p.threshold == null ? 35 : p.threshold;
    var r = 52, c = 2 * Math.PI * r, tone = p.tone || 'water';
    var a = (thr / 100) * 2 * Math.PI - Math.PI / 2;
    var x1 = 60 + Math.cos(a) * 42, y1 = 60 + Math.sin(a) * 42, x2 = 60 + Math.cos(a) * 62, y2 = 60 + Math.sin(a) * 62;
    return h('div', { className: 'ap-card ap-moisture' },
      h('div', { className: 'ap-ring ap-fg-' + tone },
        h('svg', { width: 120, height: 120, viewBox: '0 0 120 120' },
          h('circle', { cx: 60, cy: 60, r: r, fill: 'none', className: 'ap-ring-track', strokeWidth: 10 }),
          h('circle', { cx: 60, cy: 60, r: r, fill: 'none', stroke: 'currentColor', strokeWidth: 10, strokeLinecap: 'round',
            strokeDasharray: (c * v / 100) + ' ' + c, transform: 'rotate(-90 60 60)' }),
          h('line', { x1: x1, y1: y1, x2: x2, y2: y2, className: 'ap-ring-tick', strokeWidth: 3, strokeLinecap: 'round' })),
        h('span', { className: 'ap-ring-icon' }, h(Icon, { name: 'droplet', size: 30 }))),
      h('div', { className: 'ap-reading' },
        h('div', { className: 'ap-label' }, p.label || 'Soil moisture'),
        h('div', { className: 'ap-display' }, v + ' %'),
        p.note ? h('div', { className: cx('ap-caption', p.noteTone && 'ap-fg-' + p.noteTone) }, p.note) : null,
        p.raw ? h('div', { className: 'ap-caption ap-dim' }, p.raw) : null));
  }

  function TrendCard(p) {
    var s = p.series || [], W = 320, H = 64, lo = p.min == null ? 20 : p.min, hi = p.max == null ? 70 : p.max;
    var y = function (v) { return H - (v - lo) / (hi - lo) * H; }, step = W / Math.max(1, s.length - 1);
    var d = s.map(function (v, i) { return (i ? 'L' : 'M') + (i * step).toFixed(1) + ' ' + y(v).toFixed(1); }).join(' ');
    var night = p.night || [0.58, 0.91];
    return h('div', { className: 'ap-card ap-trend' },
      h('div', { className: 'ap-trend-head' }, h('span', { className: 'ap-title-md' }, p.title || 'Last 24 h'),
        h('a', { className: 'ap-link', href: '#history' }, 'History', h(Icon, { name: 'chevron', size: 16 }))),
      h('svg', { className: 'ap-trend-chart', viewBox: '0 -4 ' + W + ' ' + (H + 20), preserveAspectRatio: 'none', role: 'img', 'aria-label': 'Soil moisture over the last 24 hours' },
        h('rect', { x: W * night[0], y: -4, width: W * (night[1] - night[0]), height: H + 8, rx: 6, className: 'ap-trend-night' }),
        h('line', { x1: 0, x2: W, y1: y(p.threshold == null ? 35 : p.threshold), y2: y(p.threshold == null ? 35 : p.threshold), className: 'ap-trend-thr' }),
        h('path', { d: d, fill: 'none', className: cx('ap-trend-line', p.muted && 'ap-trend-muted'), strokeWidth: 2.5, strokeLinejoin: 'round', strokeLinecap: 'round', vectorEffect: 'non-scaling-stroke' }),
        (p.waterAt || []).map(function (i) { return h('circle', { key: i, cx: i * step, cy: H + 10, r: 4, className: 'ap-trend-event' }); })),
      h('div', { className: 'ap-trend-axis ap-caption' }, h('span', null, '−24 h'), h('span', null, '−12 h'), h('span', null, 'now')));
  }

  function NavBar(p) {
    var items = [['status', 'Status', 'dashboard'], ['history', 'History', 'chart'], ['settings', 'Settings', 'settings']];
    var act = p.active || 'status';
    return h('nav', { className: 'ap-nav' }, items.map(function (it) {
      var on = it[0] === act;
      return h('a', { key: it[0], href: '#' + it[0], className: cx('ap-nav-item', on && 'is-active'), 'aria-current': on ? 'page' : undefined },
        h('span', { className: 'ap-nav-ind' }, h(Icon, { name: it[2], size: 22 })), h('span', null, it[1]));
    }));
  }

  function SettingsGroup(p) {
    return h('section', { className: 'ap-group' }, p.title ? h('h3', { className: 'ap-label ap-group-title' }, p.title) : null,
      h('div', { className: 'ap-group-card' }, p.children));
  }

  function SettingsRow(p) {
    return h('button', { type: 'button', className: 'ap-row', onClick: p.onClick },
      h('span', { className: 'ap-row-text' }, h('span', { className: 'ap-row-label' }, p.label), p.caption ? h('span', { className: 'ap-caption' }, p.caption) : null),
      p.value != null ? h('span', { className: cx('ap-row-value', p.valueTone && 'ap-fg-' + p.valueTone) }, p.value) : null,
      p.chevron === false ? null : h(Icon, { name: 'chevron', size: 18, className: 'ap-row-chev' }));
  }

  function SegmentedControl(p) {
    var opts = p.options || ['System', 'Light', 'Dark'];
    var st = R.useState(p.value || opts[0]), val = st[0], set = st[1];
    return h('div', { className: cx('ap-seg', p.tone === 'sim' && 'ap-seg-sim'), role: 'radiogroup', 'aria-label': p.label },
      opts.map(function (o) {
        return h('button', { key: o, type: 'button', role: 'radio', 'aria-checked': o === val, className: cx('ap-seg-opt', o === val && 'is-on'),
          onClick: function () { set(o); if (p.onChange) p.onChange(o); } }, o);
      }));
  }

  function Switch(p) {
    var st = R.useState(!!p.checked), on = st[0], set = st[1];
    return h('button', { type: 'button', role: 'switch', 'aria-checked': on, 'aria-label': p.label,
      className: cx('ap-switch', on && 'is-on', p.tone === 'sim' && 'ap-switch-sim'), onClick: function () { set(!on); if (p.onChange) p.onChange(!on); } },
      h('span', { className: 'ap-switch-knob' }));
  }

  function Slider(p) {
    return h('input', { type: 'range', className: cx('ap-slider', p.tone === 'sim' && 'ap-slider-sim'), min: p.min || 0, max: p.max || 100,
      defaultValue: p.value, 'aria-label': p.label, onChange: p.onChange,
      style: { '--ap-fill': (((p.value || 0) - (p.min || 0)) / ((p.max || 100) - (p.min || 0)) * 100) + '%' } });
  }

  function NumberField(p) {
    var id = p.id || 'nf-' + String(p.label || '').replace(/\W+/g, '-').toLowerCase();
    return h('div', { className: cx('ap-field', p.error && 'is-error') },
      h('label', { htmlFor: id, className: 'ap-caption' }, p.label),
      h('div', { className: 'ap-field-box' }, h('input', { id: id, inputMode: 'decimal', defaultValue: p.value, 'aria-invalid': !!p.error }), h('span', { className: 'ap-field-unit' }, p.unit)),
      (p.error || p.helper) ? h('div', { className: cx('ap-caption', p.error && 'ap-fg-danger') }, p.error || p.helper) : null);
  }

  window.Autopot = Object.assign(window.Autopot || {}, {
    Icon: Icon, StatusChip: StatusChip, Button: Button, MetricTile: MetricTile, AlertBanner: AlertBanner,
    MoistureCard: MoistureCard, TrendCard: TrendCard, NavBar: NavBar, SettingsGroup: SettingsGroup, SettingsRow: SettingsRow,
    SegmentedControl: SegmentedControl, Switch: Switch, Slider: Slider, NumberField: NumberField, ICONS: Object.keys(PATHS)
  });
})();
