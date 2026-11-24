'use strict';
(() => {
  const $ = id => document.getElementById(id);
  const encoder = new TextEncoder();
  let status = null, online = false, translate = key => key, operation = null, message = '', sending = false, scanning = false;
  try { operation = JSON.parse(sessionStorage.getItem('picardio-wifi-request') || 'null'); } catch (_) {}
  if (operation && (!/^[a-f0-9]{32}$/.test(operation.token) || !Number.isInteger(operation.revision) || !Number.isFinite(operation.started))) operation = null;
  function remember() {
    try {
      if (operation) sessionStorage.setItem('picardio-wifi-request', JSON.stringify(operation));
      else sessionStorage.removeItem('picardio-wifi-request');
    } catch (_) {}
  }
  function valid() {
    const ssid = $('wifi-ssid').value, password = $('wifi-password').value;
    const size = encoder.encode(ssid).length;
    const clean = size > 0 && size <= 32 && !/[\u0000-\u001f\u007f]/u.test(ssid) && !Array.from(ssid).some(c => c.codePointAt(0) >= 0xd800 && c.codePointAt(0) <= 0xdfff);
    const passBytes = encoder.encode(password).length;
    const passClean = !/[\u0000-\u001f\u007f]/u.test(password) && !Array.from(password).some(c => c.codePointAt(0) >= 0xd800 && c.codePointAt(0) <= 0xdfff);
    return clean && ($('wifi-open').checked ? !password : passClean && (passBytes >= 8 && passBytes <= 63 || /^[a-fA-F0-9]{64}$/.test(password)));
  }
  function clearPassword() {
    $('wifi-password').value = '';
    $('wifi-password').type = 'password';
  }
  function render() {
    if (!$('wifi-form')) return;
    if (operation && status) {
      if (operation.key !== status.key) { operation.pending = false; message = 'WifiWebUnknown'; }
      else if (status.wifiRequest === operation.token && [2, 3, 4].includes(status.wifiResult)) {
        operation.pending = false;
        message = ['','','WifiWebSaved','WifiWebFailed','WifiWebStorage'][status.wifiResult];
      } else if ((status.wifiRevision >>> 0) !== (operation.revision >>> 0) && status.wifiRequest !== operation.token) {
        operation.pending = false; message = 'WifiWebChanged';
      } else if (Date.now() - operation.started > 45000) message = 'WifiWebUnknown';
      remember();
    }
    const busy = scanning || sending || operation?.pending || status?.wifiResult === 1 || status?.wifiRestart;
    $('wifi-status').textContent = translate(message || (operation?.pending ? online ? 'WifiWebTesting' : 'WifiWebUnknown' : ''));
    $('wifi-password').disabled = !!busy || $('wifi-open').checked;
    $('wifi-show-password').disabled = $('wifi-password').disabled;
    $('wifi-show-password').textContent = translate($('wifi-password').type === 'text' ? 'WifiHidePassword' : 'WifiShowPassword');
    $('wifi-ssid').disabled = $('wifi-open').disabled = !!busy;
    $('wifi-submit').disabled = !online || !!busy || !!operation || !valid();
    $('wifi-retry').hidden = !operation && !message;
    $('wifi-retry').disabled = !!sending || !!operation?.pending && Date.now() - operation.started < 45000 || status?.wifiResult === 1 || !!status?.wifiRestart || !online;
  }
  async function submit(event) {
    event.preventDefault();
    if (!online || !status || operation || sending || scanning || status.wifiResult === 1 || status.wifiRestart || !valid()) { message = 'WifiWebInvalid'; render(); return; }
    const token = Array.from(crypto.getRandomValues(new Uint8Array(16)), c => c.toString(16).padStart(2, '0')).join('');
    const hex = value => Array.from(encoder.encode(value), c => c.toString(16).padStart(2, '0')).join('');
    const body = [status.wifiRevision, token, $('wifi-open').checked ? 1 : 0, hex($('wifi-ssid').value), hex($('wifi-password').value)].join('\n');
    operation = {token, key: status.key, revision: status.wifiRevision, started: Date.now(), pending: true};
    remember();
    clearPassword();
    message = 'WifiWebTesting'; sending = true; render();
    try {
      const response = await fetch('/api/wifi', {method:'POST', cache:'no-store', signal:AbortSignal.timeout(6000), headers:{'Content-Type':'text/plain', 'X-Picardio-Key':operation.key}, body});
      if (!response.ok) {
        const result = await response.json();
        operation.pending = false;
        message = ['WifiWebInvalid', 'WifiWebChanged', 'WebDenied'].includes(result.error) ? result.error : 'WifiWebUnknown';
      }
    } catch (_) { message = 'WifiWebUnknown'; }
    finally { sending = false; remember(); render(); }
  }
  $('wifi-form')?.addEventListener('submit', submit);
  ['wifi-ssid', 'wifi-password'].forEach(id => $(id)?.addEventListener('input', render));
  $('wifi-show-password')?.addEventListener('click', () => {
    if ($('wifi-show-password').disabled) return;
    $('wifi-password').type = $('wifi-password').type === 'password' ? 'text' : 'password';
    render();
  });
  $('wifi-open')?.addEventListener('change', () => { clearPassword(); render(); });
  $('wifi-retry')?.addEventListener('click', () => {
    if ($('wifi-retry').disabled) return;
    operation = null; message = ''; remember(); render();
  });
  window.PicardioWifi = {
    update(next, connected, t, scanBusy = false) { status = next; online = connected; translate = t; scanning = scanBusy; render(); },
    busy() { return sending || !!operation?.pending || status?.wifiResult === 1 || !!status?.wifiRestart; },
    saved() { return message === 'WifiWebSaved' && !operation?.pending; },
    select(ssid, open) {
      $('wifi-ssid').value = ssid; $('wifi-open').checked = open; clearPassword();
      operation = null; message = ''; remember(); render();
    }
  };
})();
