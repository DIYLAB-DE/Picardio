'use strict';
(() => {
  const $ = id => document.getElementById(id);
  let language = navigator.language.startsWith('de') ? 0 : 1, state = null, online = false;
  let polling = false, changingLanguage = false, languageError = '';
  let scan = {revision:0, state:0, networks:[]}, scanning = false, scanAfter = 0, scanStarted = 0, scanError = '', initialScan = false;
  let signature = '', selected = '';
  let restartAt = null;
  let macValue = '', macCopyResult = '', copyingMac = false;
  const t = key => window.PICARDIO_TEXTS[key]?.[language] || key;
  function translate() {
    document.documentElement.lang = language ? 'en' : 'de';
    document.querySelectorAll('[data-text]').forEach(e => { e.textContent = t(e.dataset.text); });
    document.querySelectorAll('[data-label]').forEach(e => e.setAttribute('aria-label', t(e.dataset.label)));
  }
  function render() {
    window.PicardioWifi.update(state, online, t, (scanning || scan.state === 1) || changingLanguage);
    const busy = window.PicardioWifi.busy(), saved = window.PicardioWifi.saved(), scanBusy = scanning || scan.state === 1;
    const restarting = !!state?.wifiRestart;
    $('connection').textContent = t(restarting ? 'WifiRestartTitle' : online ? 'WebConnected' : 'WebConnecting');
    $('preview').hidden = !state?.preview;
    const mac = /^(?:[0-9A-F]{2}:){5}[0-9A-F]{2}$/.test(state?.wifiMac || '') ? state.wifiMac : '';
    if (macValue !== mac) { macValue = mac; macCopyResult = ''; }
    if ($('wifi-mac').value !== mac) $('wifi-mac').value = mac;
    $('wifi-mac').placeholder = t('WifiMacUnavailable');
    $('wifi-mac-copy').disabled = !mac || copyingMac;
    $('wifi-mac-status').textContent = t(macCopyResult);
    $('wifi-warning').hidden = !state?.wifiSaved;
    $('wifi-scan').disabled = !online || busy || scanBusy || state?.wifiState === 1 || saved;
    $('wifi-scan-status').textContent = t(scanError || (scanBusy ? 'WifiScanning' : scan.state === 3 ? 'WifiScanFailed' : scan.state === 2 ? scan.networks.length ? scan.limited ? 'WifiScanLimited' : '' : 'WifiScanEmpty' : ''));
    $('wifi-open-choice').hidden = !$('wifi-open').checked && !$('wifi-manual').open;
    $('wifi-selected').hidden = !$('wifi-ssid').value;
    $('wifi-selected').textContent = $('wifi-ssid').value;
    const next = JSON.stringify([scan.networks, language, selected, busy, scanBusy]);
    if (signature !== next) {
      signature = next; $('wifi-networks').replaceChildren();
      for (const network of scan.networks) {
        const button = document.createElement('button'), name = document.createElement('span'), detail = document.createElement('small');
        const identity = JSON.stringify([network.ssid, network.open]);
        button.type = 'button'; button.className = 'network-choice'; button.disabled = busy || scanBusy;
        button.setAttribute('aria-pressed', String(identity === selected));
        name.textContent = network.ssid;
        detail.textContent = t(network.open ? 'WifiOpenNetwork' : 'WifiSecured') + ' · ' + t(network.rssi >= -55 ? 'WifiSignalStrong' : network.rssi >= -70 ? 'WifiSignalGood' : 'WifiSignalWeak');
        button.append(name, detail);
        button.addEventListener('click', () => {
          if (window.PicardioWifi.busy() || scanning) return;
          selected = identity; window.PicardioWifi.select(network.ssid, network.open);
          $('wifi-manual').open = false; render();
          if (!network.open) $('wifi-password').focus();
        });
        $('wifi-networks').append(button);
      }
    }
    for (const [index, id] of ['language-de', 'language-en'].entries()) {
      $(id).setAttribute('aria-pressed', String(index === language)); $(id).classList.toggle('selected', index === language);
      $(id).disabled = !online || changingLanguage || [0,2].includes(state?.languageState) || busy || saved;
    }
    $('language-status').textContent = t(languageError || (state?.languageState === 4 ? 'FavoriteError' : ''));
    $('setup-intro').hidden = saved || restarting; $('setup-fields').hidden = saved || restarting; $('setup-success').hidden = !saved && !restarting;
    const restartSeconds = restartAt === null ? 0 : Math.max(0, Math.ceil((restartAt - performance.now()) / 1000));
    $('wifi-restart').textContent = t(restartSeconds ? 'WifiRestartCountdown' : 'WifiRestarting').replace('{seconds}', restartSeconds);
    const seconds = state?.wifiSetupSeconds || 0;
    $('wifi-remaining').textContent = !restarting && state?.wifiSetup ? t('WifiTimeLeft') + ' · ' + Math.floor(seconds / 60) + ':' + String(seconds % 60).padStart(2,'0') : '';
  }
  async function findNetworks() {
    if (!online || scanning || window.PicardioWifi.busy() || window.PicardioWifi.saved()) return;
    scanning = true; scanAfter = scan.revision; scanStarted = Date.now(); scanError = ''; render();
    try {
      const response = await fetch('/api/wifi/scan', {method:'POST', cache:'no-store', headers:{'X-Picardio-Key':state.key}, signal:AbortSignal.timeout(6000)});
      if (!response.ok) { scanning = false; scanError = response.status === 409 ? 'WifiScanBusy' : 'WifiScanFailed'; }
    } catch (_) { scanError = 'WifiScanFailed'; }
    render();
  }
  $('wifi-mac-copy').addEventListener('click', async () => {
    if (!macValue || copyingMac) return;
    const mac = macValue;
    copyingMac = true; macCopyResult = ''; render();
    let copied = false;
    if (navigator.clipboard?.writeText) {
      try { await navigator.clipboard.writeText(mac); copied = true; } catch (_) {}
    }
    if (!copied && macValue === mac) {
      // Der lokale HTTP-Assistent benötigt den Kopierweg über die sichtbare Auswahl.
      const field = $('wifi-mac');
      field.focus(); field.select(); field.setSelectionRange(0, mac.length);
      try { copied = document.execCommand('copy'); } catch (_) {}
    }
    if (macValue === mac) macCopyResult = copied ? 'WifiMacCopied' : 'WifiMacCopyFailed';
    copyingMac = false; render();
  });
  async function poll() {
    if (polling || restartAt !== null && performance.now() >= restartAt) return;
    polling = true;
    try {
      const response = await fetch('/api/state', {cache:'no-store', signal:AbortSignal.timeout(4000)});
      if (!response.ok) throw Error();
      const next = await response.json();
      if (state && state.key !== next.key) { initialScan = false; scanning = false; signature = ''; }
      state = next; online = true;
      if (state.wifiRestart) {
        const deadline = performance.now() + state.wifiRestartSeconds * 1000;
        restartAt = restartAt === null ? deadline : Math.min(restartAt, deadline);
      }
      if (language !== state.language) { language = state.language; translate(); signature = ''; }
      if (!state.wifiRestart) {
        const result = await fetch('/api/wifi/scan', {cache:'no-store', signal:AbortSignal.timeout(4000)});
        if (result.ok) {
          scan = await result.json();
          if (scanning && scan.revision !== scanAfter && [2,3].includes(scan.state)) { scanning = false; scanError = ''; }
        }
      }
      if (scanning && Date.now() - scanStarted > 12000) { scanning = false; scanError = 'WifiScanFailed'; }
      window.PicardioWifi.update(state, online, t, (scanning || scan.state === 1) || changingLanguage);
      if (!initialScan && state.wifiState !== 1 && !window.PicardioWifi.busy() && !window.PicardioWifi.saved()) {
        initialScan = true;
        if (scan.state !== 1) await findNetworks();
      }
    } catch (_) { online = false; }
    finally { polling = false; render(); }
  }
  for (const [index, id] of ['language-de', 'language-en'].entries()) $(id).addEventListener('click', async () => {
    if (!online || changingLanguage || state?.wifiRestart) return;
    changingLanguage = true; languageError = ''; render();
    try {
      const response = await fetch('/api/command', {method:'POST', cache:'no-store', headers:{'X-Picardio-Key':state.key}, body:'language ' + index, signal:AbortSignal.timeout(4000)});
      if (!response.ok) languageError = 'FavoriteError';
    } catch (_) { languageError = 'WebUncertain'; }
    changingLanguage = false; await poll();
  });
  $('wifi-scan').addEventListener('click', findNetworks);
  $('wifi-manual').addEventListener('toggle', render);
  $('wifi-ssid').addEventListener('input', () => { selected = ''; render(); });
  $('wifi-open').addEventListener('change', render);
  translate(); render(); poll(); setInterval(poll, 1200); setInterval(() => { if (restartAt !== null) render(); }, 250);
})();
