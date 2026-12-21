// Firebase kurallarini emulatorde dener. Gercek veritabanina dokunmaz.
// Calistirma: cd firebase && npx firebase-tools@14 emulators:exec --only database --project demo-smartdesk "node --test test/kurallar.test.mjs"
import { test, before } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';

const HOST = 'http://127.0.0.1:9000';
const NS = 'demo-smartdesk-kural';
const b64 = (o) => Buffer.from(JSON.stringify(o)).toString('base64url');
const jeton = (uid) => {
  const t = Math.floor(Date.now() / 1000);
  return `${b64({ alg: 'none', typ: 'JWT' })}.${b64({
    iss: 'https://securetoken.google.com/demo-smartdesk', aud: 'demo-smartdesk',
    sub: uid, user_id: uid, iat: t, auth_time: t, exp: t + 3600, firebase: { sign_in_provider: 'password', identities: {} },
  })}.`;
};
const KIM = { masa: jeton('uid-masa'), uygulama: jeton('uid-uygulama'), yabanci: jeton('uid-yabanci'), kimse: null };

async function istek(yontem, yol, govde, kim) {
  const u = new URL(`${HOST}${yol}.json`);
  u.searchParams.set('ns', NS);
  const baslik = { 'Content-Type': 'application/json' };
  if (kim === 'yonetici') baslik.Authorization = 'Bearer owner';
  else if (KIM[kim]) u.searchParams.set('auth', KIM[kim]);
  const r = await fetch(u, { method: yontem, headers: baslik, body: govde === undefined ? undefined : typeof govde === 'string' ? govde : JSON.stringify(govde) });
  return { kod: r.status, metin: await r.text() };
}
const izin = async (...a) => { const r = await istek(...a); assert.equal(r.kod, 200, `${a[0]} ${a[1]} (${a[3]}) -> ${r.kod} ${r.metin}`); };
const ret = async (...a) => { const r = await istek(...a); assert.equal(r.kod, 401, `${a[0]} ${a[1]} (${a[3]}) reddedilmeliydi -> ${r.kod}`); };

const SV = { '.sv': 'timestamp' };
const DURUM = { mod: 'CALISMA', masada: true, hareket: false, kalanSn: 1432, hedefSn: 1500, oturumSn: 68, bugunCalismaSn: 5120, bugunMola: 3,
  bugunOturum: 3, isik: 72, isikHam: 1146, sicaklik: 22.5, nem: 41, gurultu: 1, mesafe: null, guncelleme: SV };
const GUN = { calismaSn: 5120, molaSayisi: 3, oturumSayisi: 3 };
const OLCUM = { mod: 'CALISMA', masadaSn: 58, isik: 64, sicaklik: 24.5, nem: 45, gurultu: 3, mesafe: 46 };
const AYAR = { calismaDk: 25, molaDk: 5, mesafeCm: 60, buzzer: true, otoBaslat: true };
const OTURUM = { sureSn: 1500, tamamlandi: true, ortIsik: 70, ortSicaklik: null, gurultu: 12, baslangic: 1797104213000, bitis: SV };

before(async () => {
  await izin('PUT', '/.settings/rules', readFileSync(new URL('../database.rules.json', import.meta.url), 'utf8'), 'yonetici');
  await izin('PUT', '/yetkiler', { 'uid-masa': 'masa', 'uid-uygulama': 'uygulama' }, 'yonetici');
});

test('kartin gonderdigi her istek kabul edilir', async () => {
  await izin('PUT', '/smartdesk/kontrol/ayarlar', AYAR, 'masa');                 // ilk acilis varsayilanlari
  await izin('PATCH', '/smartdesk', { durum: DURUM, 'gunluk/2026-12-20': GUN }, 'masa');
  await izin('PATCH', '/smartdesk', { durum: { ...DURUM, sicaklik: null, nem: null } }, 'masa');
  await izin('GET', '/smartdesk/kontrol', undefined, 'masa');
  await izin('GET', '/smartdesk/gunluk/2026-12-20', undefined, 'masa');
  await izin('POST', '/smartdesk/oturumlar', OTURUM, 'masa');
  await izin('PATCH', '/smartdesk/olcumler', { '2026-12-20/14:32': OLCUM, '2026-12-20/14:33': { ...OLCUM, mesafe: null } }, 'masa');
  await izin('PUT', '/smartdesk/olcumler/2026-12-20/14:34', OLCUM, 'masa');
  await izin('PATCH', '/smartdesk', { 'durum/mod': 'KAPALI', 'durum/masada': false, 'durum/kalanSn': 0, 'durum/guncelleme': SV, 'gunluk/2026-12-20': GUN }, 'masa');
  await izin('PATCH', '/smartdesk/durum', { mod: 'KAPALI', guncelleme: SV }, 'masa');
});

test('uygulamanin gonderdigi her istek kabul edilir', async () => {
  await izin('GET', '/smartdesk/durum', undefined, 'uygulama');
  await izin('GET', '/smartdesk/olcumler/2026-12-20', undefined, 'uygulama');
  await izin('PUT', '/smartdesk/kontrol/ayarlar', AYAR, 'uygulama');
  await izin('PUT', '/smartdesk/kontrol/ayarlar', { ...AYAR, lcdDil: 'en' }, 'uygulama');   // LCD dili (istege bagli)
  await izin('PUT', '/smartdesk/kontrol/ayarlar', { ...AYAR, lcdDil: 'tr' }, 'uygulama');
  for (const islem of ['baslat', 'duraklat', 'devam', 'mola', 'atla', 'sifirla', 'bip', 'kapat', 'ac'])
    await izin('PUT', '/smartdesk/kontrol/komut', { komutId: Date.now(), islem }, 'uygulama');
});

test('giris yapmayan ve yetkisiz hesap hicbir sey yapamaz', async () => {
  for (const kim of ['kimse', 'yabanci']) {
    await ret('GET', '/smartdesk', undefined, kim);
    await ret('GET', '/smartdesk/durum', undefined, kim);
    await ret('PUT', '/smartdesk/kontrol/komut', { komutId: 1, islem: 'kapat' }, kim);
    await ret('PUT', '/smartdesk/durum', DURUM, kim);
    await ret('DELETE', '/smartdesk', undefined, kim);
  }
});

test('roller birbirinin isini yapamaz', async () => {
  await ret('PUT', '/smartdesk/kontrol/komut', { komutId: 1, islem: 'kapat' }, 'masa');
  await ret('PUT', '/smartdesk/kontrol/ayarlar', AYAR, 'masa');                  // ayar artik var
  await ret('PUT', '/smartdesk/durum', DURUM, 'uygulama');
  await ret('PUT', '/smartdesk/gunluk/2026-12-20', GUN, 'uygulama');
  await ret('POST', '/smartdesk/oturumlar', OTURUM, 'uygulama');
});

test('gecmis silinemez', async () => {
  for (const kim of ['masa', 'uygulama'])
    for (const yol of ['/smartdesk', '/smartdesk/oturumlar', '/smartdesk/olcumler', '/smartdesk/olcumler/2026-12-20/14:32', '/smartdesk/gunluk/2026-12-20'])
      await ret('DELETE', yol, undefined, kim);
});

test('bozuk veri reddedilir', async () => {
  await ret('PUT', '/smartdesk/kontrol/komut', { komutId: 1, islem: 'format' }, 'uygulama');
  await ret('PUT', '/smartdesk/kontrol/komut', { komutId: 1, islem: 'ac', fazla: 1 }, 'uygulama');
  await ret('PUT', '/smartdesk/kontrol/ayarlar', { ...AYAR, calismaDk: 100000 }, 'uygulama');
  await ret('PUT', '/smartdesk/kontrol/ayarlar', { ...AYAR, lcdDil: 'de' }, 'uygulama');
  await ret('PUT', '/smartdesk/kontrol/ayarlar', { ...AYAR, lcdDil: 1 }, 'uygulama');
  await ret('PUT', '/smartdesk/durum', { ...DURUM, mod: 'HACK' }, 'masa');
  await ret('PUT', '/smartdesk/gunluk/bugun', GUN, 'masa');
  await ret('PUT', '/smartdesk/olcumler/2026-12-20/99', OLCUM, 'masa');
  await ret('PUT', '/smartdesk/baska', { a: 1 }, 'masa');
});

test('kimse yetki listesini okuyamaz ve degistiremez', async () => {
  for (const kim of ['kimse', 'yabanci', 'masa', 'uygulama']) {
    await ret('GET', '/yetkiler', undefined, kim);
    await ret('PUT', '/yetkiler/uid-yabanci', '"masa"', kim);   // gecerli JSON metni
  }
});
