// Service Worker — 离线缓存 + 添加到主屏幕支持
// 对应固件 comm/wifi_manager.h 的离线降级策略
const CACHE = 'smartknob-v1.2.0';
const FILES = [
  'index.html',
  'manifest.json',
  'sw.js',
  'test.mp4'
];

// 安装：预缓存核心文件
self.addEventListener('install', e => {
  e.waitUntil(
    caches.open(CACHE).then(c => c.addAll(FILES)).then(() => self.skipWaiting())
  );
});

// 激活：清理旧缓存
self.addEventListener('activate', e => {
  e.waitUntil(
    caches.keys().then(keys =>
      Promise.all(keys.filter(k => k !== CACHE).map(k => caches.delete(k)))
    ).then(() => self.clients.claim())
  );
});

// 抓取：缓存优先，回退网络（摄像头/语音 API 仍走在线）
self.addEventListener('fetch', e => {
  if (e.request.method !== 'GET') return;
  e.respondWith(
    caches.match(e.request).then(r => r || fetch(e.request).catch(() => caches.match('index.html')))
  );
});
