'use strict';
(() => {
  const $ = id => document.getElementById(id);
  const texts = window.PICARDIO_TEXTS;
  let language = navigator.language.startsWith('de') ? 0 : 1;
  let state = null, stations = [], files = null, online = false, busy = false, polling = false;
  let stationRevision = -1, stationSignature = '', fileSignature = '', activeTab = 'radio';
  let feedbackKey = '', feedbackUntil = 0;
  const feedbackKeys = ['WebConnecting', 'WebOffline', 'WebBusy', 'WebInvalid', 'WebRejected', 'WebUncertain', 'WebDenied', 'WebNotFound', 'WebChanged', 'WebRequested', 'FavoriteSaved', 'FavoriteError', 'WebListExported'];
  let uploadXhr = null, uploadMessage = '', uploadTarget = '', uploadMedia = 0, uploadSeen = '';
  const COVER_SIZE = 256;
  let coverLoaded = '', coverRequest = null;
  let uploadBefore = 0, uploadUncertain = false, uploadAborted = false;
  let editor = null, listDraft = null, listLoading = false;
  let brightnessDraft = null, brightnessPending = null, brightnessMessage = '';
  let screenshotBusy = false, screenshotMessage = '';
  const encoder = new TextEncoder();
  const uploadResults = ['WebUploadSaved', 'WebUploadCancelled', 'WebUploadInvalid', 'WebUploadExists', 'WebUploadCard', 'WebUploadError', 'WebUploadRecovery'];
  const icons = {
    play: '<path d="M7 4v16l13-8z"/>', pause: '<path d="M6 4h4v16H6zm8 0h4v16h-4z"/>',
    stop: '<path d="M5 5h14v14H5z"/>', previous: '<path d="M4 5h3v14H4zm15 0L8 12l11 7z"/>',
    next: '<path d="M17 5h3v14h-3zM5 5v14l11-7z"/>', minus: '<path d="M4 11h16v2H4z"/>',
    plus: '<path d="M11 4h2v7h7v2h-7v7h-2v-7H4v-2h7z"/>',
    up: '<path d="m4 12 8-8 8 8-2 2-5-5v11h-2V9l-5 5z"/>',
    star: '<path d="m12 2 3.1 6.3 6.9 1-5 4.9 1.2 6.8-6.2-3.2L5.8 21 7 14.2 2 9.3l6.9-1z"/>'
  };
  function t(key) { return texts[key]?.[language] || texts.WebInvalid[language]; }
  function label(element, key) { element.setAttribute('aria-label', t(key)); element.title = t(key); }
  function icon(element, name) {
    if (element.dataset.renderedIcon === name) return;
    element.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true">' + icons[name] + '</svg>';
    element.dataset.renderedIcon = name;
  }
  function translate() {
    document.documentElement.lang = language ? 'en' : 'de';
    document.querySelectorAll('[data-text]').forEach(e => { e.textContent = t(e.dataset.text); });
    document.querySelectorAll('[data-label]').forEach(e => label(e, e.dataset.label));
    document.querySelectorAll('[data-placeholder]').forEach(e => { e.placeholder = t(e.dataset.placeholder); });
    document.querySelectorAll('[data-icon]').forEach(e => icon(e, e.dataset.icon));
  }
  function feedback(key, duration = 6000) { feedbackKey = key; feedbackUntil = Date.now() + duration; renderFeedback(); }
  function renderFeedback() {
    let key = !online ? (state ? 'WebOffline' : 'WebConnecting') : Date.now() <= feedbackUntil ? feedbackKey : '';
    if (key && !feedbackKeys.includes(key)) key = 'WebInvalid';
    document.querySelectorAll('.feedback [data-text]').forEach(element => {
      element.classList.toggle('is-visible', element.dataset.text === key);
    });
  }
  async function api(path, options = {}) {
    let response;
    try { response = await fetch(path, {cache: 'no-store', signal: AbortSignal.timeout(6000), ...options}); }
    catch (_) { throw new Error('WebUncertain'); }
    let data;
    try { data = await response.json(); } catch (_) { throw new Error('WebUncertain'); }
    if (!response.ok) throw new Error(texts[data.error] ? data.error : 'WebInvalid');
    return data;
  }
  async function command(value) {
    if (!online || busy || !state) return;
    busy = true; enableControls();
    try {
      await api('/api/command', {method: 'POST', headers: {'Content-Type': 'text/plain', 'X-Picardio-Key': state.key}, body: value});
      feedback('WebRequested', 2200);
    } catch (error) { feedback(error.message); }
    finally { busy = false; await poll(); enableControls(); }
  }
  function enableControls() {
    document.querySelectorAll('[data-command]').forEach(e => {
      const cmd = e.dataset.command;
      e.disabled = !online || busy || !!uploadXhr;
      if (['sd.previous', 'sd.next'].includes(cmd)) e.disabled ||= !state?.trackCount;
      if (cmd === 'sd.play') e.disabled ||= !state?.trackCount && state?.source !== 1;
      if (cmd === 'sd.stop') e.disabled ||= state?.source !== 1 && state?.folderState !== 1;
      if (cmd === 'sd.shuffle 1') e.disabled ||= state?.sdState !== 2;
      if (['radio.play', 'radio.previous', 'radio.next'].includes(cmd)) e.disabled ||= state?.stationState !== 1;
      if (cmd.startsWith('favorite ')) e.disabled ||= state?.stationSave === 1;
      if (cmd.startsWith('language ')) e.disabled ||= state?.languageState === 0 || state?.languageState === 2;
      if (cmd === 'sd.parent') e.disabled ||= !files || files.path === '/' || ![1, 2].includes(files.state);
      if (cmd.startsWith('sd.select ') || cmd.startsWith('sd.folder ')) e.disabled ||= !files || files.id !== state?.browserId || ![1, 2].includes(state?.browserState);
    });
    renderDisplay();
    document.querySelectorAll('[data-edit]').forEach(e => { e.disabled = !online || !!editor || !!listDraft || listLoading || !!uploadXhr || state?.stationSave === 1; });
    ['list-sort', 'list-import', 'list-export'].forEach(id => { $(id).disabled = !online || !!editor || !!listDraft || listLoading || !!uploadXhr || state?.stationSave === 1; });
  }
  function stateText(source) {
    if (!online) return t('Disconnected');
    if (state.source === 2) return t('Greeting');
    if (state.source !== source) {
      if (state.state === 6) return t(source ? 'RadioActive' : 'SdActive');
      if (state.state === 9) return t('Pause');
      return t([2, 3, 4, 5].includes(state.state) ? 'RadioUpdating' : 'NoPlayback');
    }
    const common = ['RadioUpdating', 'FileStopped', 'RadioUpdating', 'RadioWaitingWifi', source ? 'FileLoading' : 'RadioConnecting', 'RadioBuffering', 'RadioPlaying', source ? 'FileError' : 'RadioError', 'ServiceError', 'Pause', 'FileFinished'];
    return t(common[state.state] || 'ServiceError');
  }
  function time(seconds) { return Math.floor(seconds / 60).toString().padStart(2, '0') + ':' + (seconds % 60).toString().padStart(2, '0'); }
  function render() {
    $('connection').textContent = t(online ? 'WebConnected' : state ? 'Disconnected' : 'WebConnecting');
    renderFeedback();
    renderCover();
    if (!state) { enableControls(); return; }
    $('preview').hidden = !state.preview;
    $('radio-state').textContent = stateText(0);
    $('sd-state').textContent = stateText(1);
    const selected = stations.find(s => s.id === state.selected);
    $('radio-name').textContent = state.source === 0 && [2, 3, 4, 5, 6].includes(state.state) ? state.stationName || 'Picardio' : selected?.name || 'Picardio';
    $('radio-title').textContent = state.source === 0 ? state.title || t('NoMetadata') : t(state.source === 2 ? 'Greeting' : 'SdActive');
    $('radio-selected').textContent = state.source === 0 && state.state === 6 && state.stationIndex === -1 && !state.stationMappingPending ? t('WebListDetached') : selected ? t(selected.id === state.playingStation ? 'WebStationStored' : 'SelectedStation') + ': ' + selected.name : '';
    const radioActive = state.source === 0 && [2, 3, 4, 5, 6].includes(state.state);
    $('radio-play').dataset.command = radioActive ? 'radio.stop' : 'radio.play';
    label($('radio-play'), radioActive ? 'Stop' : 'Play'); icon($('radio-play'), radioActive ? 'stop' : 'play');
    $('sd-title').textContent = state.source === 1 ? state.title || state.file.split('/').pop() || t('SelectFile') : state.selectedFile || t('SelectFile');
    $('sd-artist').textContent = state.source === 1 ? state.artist || state.file.slice(0, state.file.lastIndexOf('/')) : t('WebSdHint');
    label($('sd-play'), state.source === 1 && state.state === 6 ? 'Pause' : 'Play');
    icon($('sd-play'), state.source === 1 && state.state === 6 ? 'pause' : 'play');
    const elapsed = state.source === 1 ? state.elapsed : 0, duration = state.source === 1 ? state.duration : 0;
    $('elapsed').textContent = time(elapsed); $('duration').textContent = duration ? time(duration) : '--:--';
    $('track-progress').max = duration || 1; $('track-progress').value = duration ? Math.min(elapsed, duration) : 0;
    const folderKeys = ['', 'FolderLoading', 'FolderEmpty', 'NoDirectTracks', 'FileError', 'BrowserLimited', 'NoTracks'];
    $('folder-status').textContent = state.folderState ? t(folderKeys[state.folderState]) : state.trackCount ? (state.trackIndex + 1) + ' / ' + state.trackCount : '';
    document.querySelectorAll('.volume-value').forEach(e => { e.textContent = state.volume; });
    $('all-filter').classList.toggle('selected', !state.favorites); $('all-filter').setAttribute('aria-pressed', !state.favorites);
    $('favorite-filter').classList.toggle('selected', !!state.favorites); $('favorite-filter').setAttribute('aria-pressed', !!state.favorites);
    [0, 1].forEach(lang => { const e = $(lang ? 'language-en' : 'language-de'); e.classList.toggle('selected', language === lang); e.setAttribute('aria-pressed', language === lang); });
    $('language-status').textContent = state.languageState === 2 ? t('FavoriteSaving') : state.languageState === 3 ? t('WebSaved') : state.languageState === 4 ? t('FavoriteError') : '';
    renderRepeat(); renderShuffle();
    renderStations(); renderEditor(); renderList(); renderFiles(); renderUpload(); enableControls();
  }
  function renderRepeat() {
    ['off', 'one', 'all'].forEach((name, index) => { const e = $('repeat-' + name); e.classList.toggle('selected', state.sdRepeat === index); e.setAttribute('aria-pressed', state.sdRepeat === index); });
  }
  function renderShuffle() {
    ['off', 'on'].forEach((name, index) => { const e = $('shuffle-' + name); e.classList.toggle('selected', state.sdShuffle === index); e.setAttribute('aria-pressed', state.sdShuffle === index); });
  }
  function renderDisplay() {
    const valid = Number.isInteger(state?.brightness) && state.brightness >= 5 && state.brightness <= 100;
    if (brightnessPending?.returned) {
      const active = brightnessPending;
      if (state?.key !== active.key || Date.now() - active.started > 20000) {
        brightnessMessage = 'WebUncertain'; brightnessPending = null;
      } else if (state.brightnessRevision !== active.revision && state.brightnessState !== 2) {
        const own = state.brightnessRevision === ((active.revision + 1) >>> 0);
        const saved = own && state.brightnessState === 3 && state.brightness === active.value;
        brightnessMessage = saved ? 'WebSaved' : own && state.brightnessState === 4 ? 'FavoriteError' : 'WebUncertain';
        if (saved) brightnessDraft = null;
        brightnessPending = null;
      }
    }
    $('brightness').value = brightnessDraft ?? (valid ? state.brightness : 47);
    $('brightness-draft').textContent = $('brightness').value + '%';
    $('brightness-confirmed').textContent = valid ? state.brightness + '%' : '--';
    $('brightness').disabled = !online || !valid || !!brightnessPending || [0, 2].includes(state?.brightnessState);
    $('brightness-save').disabled = $('brightness').disabled || busy || !!uploadXhr || brightnessDraft === null || brightnessDraft === state?.brightness;
    $('brightness-status').textContent = brightnessPending || state?.brightnessState === 2 ? t('FavoriteSaving') : brightnessMessage ? t(brightnessMessage) : '';
    $('screenshot-save').disabled = !online || screenshotBusy || !!uploadXhr || !state?.screenshotAvailable;
    $('screenshot-status').textContent = screenshotBusy ? t('ScreenshotBusy') : screenshotMessage ? t(screenshotMessage) : '';
  }
  $('brightness').addEventListener('input', () => {
    if ($('brightness').disabled) return;
    const value = Number($('brightness').value);
    if (!Number.isInteger(value) || value < 5 || value > 100) return;
    brightnessDraft = value; brightnessMessage = ''; renderDisplay();
  });
  $('brightness-form').addEventListener('submit', async event => {
    event.preventDefault();
    if ($('brightness-save').disabled || brightnessPending) return;
    const active = {key:state.key, revision:state.brightnessRevision, value:brightnessDraft, started:Date.now(), returned:false};
    brightnessPending = active; brightnessMessage = ''; renderDisplay();
    try {
      const result = await api('/api/command', {method:'POST', headers:{'Content-Type':'text/plain', 'X-Picardio-Key':active.key}, body:'brightness ' + active.value});
      if (!result.accepted) throw new Error('WebUncertain');
      active.returned = true;
    } catch (error) { brightnessMessage = error.message; brightnessPending = null; }
    await poll(); renderDisplay();
  });
  function rgb565Pixels(buffer, width, height, format, expectedWidth, expectedHeight, errorKey) {
    if (width !== String(expectedWidth) || height !== String(expectedHeight) || format !== 'RGB565BE' || buffer.byteLength !== expectedWidth * expectedHeight * 2) throw new Error(errorKey);
    const source = new Uint8Array(buffer), pixels = new Uint8ClampedArray(expectedWidth * expectedHeight * 4);
    for (let i = 0, target = 0; i < source.length; i += 2, target += 4) {
      const rgb = (source[i] << 8) | source[i + 1], red = (rgb >> 11) & 31, green = (rgb >> 5) & 63, blue = rgb & 31;
      pixels[target] = (red << 3) | (red >> 2); pixels[target + 1] = (green << 2) | (green >> 4);
      pixels[target + 2] = (blue << 3) | (blue >> 2); pixels[target + 3] = 255;
    }
    return pixels;
  }
  function screenshotPixels(buffer, width, height, format) {
    return rgb565Pixels(buffer, width, height, format, 240, 320, 'ScreenshotUnavailable');
  }
  function coverIdentity() {
    if (!online || activeTab !== 'sd' || state?.source !== 1 || state.sdState !== 2 || state.coverState !== 2 || !state.coverId || !Number.isInteger(state.coverRevision)) return '';
    return [state.key, state.generation, state.media, state.coverId, state.coverRevision].join('|');
  }
  function coverPlaceholder(key) {
    label($('sd-cover-placeholder'), key);
    $('sd-cover-label').textContent = t(key);
  }
  async function renderCover() {
    const key = coverIdentity(), canvas = $('sd-cover'), placeholder = $('sd-cover-placeholder');
    if (coverRequest && coverRequest.key !== key) { coverRequest.controller.abort(); coverRequest = null; }
    if (!key) coverLoaded = '';
    const visible = !!key && coverLoaded === key;
    canvas.hidden = !visible; placeholder.hidden = visible;
    coverPlaceholder(online && state?.source === 1 && (state.coverState === 1 || !!key && !visible) ? 'CoverLoading' : 'CoverMissing');
    if (!key || visible || coverRequest || uploadXhr) return;
    const pending = {key, id:String(state.coverId), revision:String(state.coverRevision), controller:new AbortController()};
    coverRequest = pending;
    const timeout = setTimeout(() => pending.controller.abort(), 6000);
    try {
      const response = await fetch('/api/cover', {cache:'no-store', headers:{'X-Picardio-Cover':pending.id, 'X-Picardio-Revision':pending.revision}, signal:pending.controller.signal});
      if (!response.ok || response.headers.get('X-Picardio-Cover') !== pending.id || response.headers.get('X-Picardio-Revision') !== pending.revision) throw new Error('WebChanged');
      const pixels = rgb565Pixels(await response.arrayBuffer(), response.headers.get('X-Picardio-Width'), response.headers.get('X-Picardio-Height'), response.headers.get('X-Picardio-Format'), COVER_SIZE, COVER_SIZE, 'WebInvalid');
      // Verspätete Antworten dürfen weder einen Titelwechsel noch einen neuen Upload überholen.
      if (coverRequest !== pending || coverIdentity() !== key) return;
      const context = canvas.getContext('2d');
      if (!context) throw new Error('WebInvalid');
      const frame = context.createImageData(COVER_SIZE, COVER_SIZE); frame.data.set(pixels); context.putImageData(frame, 0, 0);
      coverLoaded = key; canvas.hidden = false; placeholder.hidden = true;
    } catch (_) {
      if (coverRequest === pending) coverPlaceholder('CoverMissing');
    } finally {
      clearTimeout(timeout);
      if (coverRequest === pending) coverRequest = null;
    }
  }
  async function saveScreenshot() {
    if ($('screenshot-save').disabled || screenshotBusy) return;
    screenshotBusy = true; screenshotMessage = ''; renderDisplay();
    try {
      const response = await fetch('/api/screenshot', {method:'POST', cache:'no-store', headers:{'X-Picardio-Key':state.key}, signal:AbortSignal.timeout(8000)});
      if (!response.ok) {
        const error = await response.json(); throw new Error(texts[error.error] ? error.error : 'ScreenshotUnavailable');
      }
      const pixels = screenshotPixels(await response.arrayBuffer(), response.headers.get('X-Picardio-Width'), response.headers.get('X-Picardio-Height'), response.headers.get('X-Picardio-Format'));
      const canvas = document.createElement('canvas'); canvas.width = 240; canvas.height = 320;
      const context = canvas.getContext('2d');
      if (!context) throw new Error('ScreenshotUnavailable');
      const frame = context.createImageData(240, 320); frame.data.set(pixels); context.putImageData(frame, 0, 0);
      const png = await new Promise(resolve => canvas.toBlob(resolve, 'image/png'));
      if (!png || png.type !== 'image/png') throw new Error('ScreenshotUnavailable');
      const url = URL.createObjectURL(png);
      try {
        const link = document.createElement('a'); link.href = url; link.download = 'picardio-screenshot.png'; link.click();
      } finally { setTimeout(() => URL.revokeObjectURL(url), 1000); }
      screenshotMessage = 'ScreenshotDownloaded';
    } catch (error) { screenshotMessage = texts[error.message] ? error.message : 'ScreenshotUnavailable'; }
    finally { screenshotBusy = false; renderDisplay(); }
  }
  $('screenshot-save').addEventListener('click', saveScreenshot);
  function button(text, action, className) {
    const e = document.createElement('button'); e.textContent = text; e.dataset.command = action; e.className = className; return e;
  }
  function renderStations() {
    const signature = [stationRevision, language, online, state.favorites, state.selected, state.playingStation, $('search').value].join('|');
    if (signature === stationSignature) return;
    stationSignature = signature;
    const list = $('station-list'); list.replaceChildren();
    const query = $('search').value.trim().toLocaleLowerCase();
    const visible = stations.filter(s => s.url && (!state.favorites || s.favorite) && (s.name + s.shortName).toLocaleLowerCase().includes(query));
    $('station-count').textContent = visible.length.toString().padStart(2, '0');
    if (!visible.length) { const p = document.createElement('p'); p.className = 'small'; p.textContent = t(state.stationState !== 1 ? state.stationState === 0 ? 'StationsLoading' : 'ServiceError' : query ? 'WebNoResults' : state.favorites ? 'NoFavorites' : 'NoStations'); list.append(p); }
    visible.forEach(station => {
      const row = document.createElement('div'); row.className = 'row'; row.classList.toggle('playing', online && station.id === state.playingStation); row.classList.toggle('chosen', station.id === state.selected);
      const select = button('', 'station ' + station.id, 'entry');
      const number = document.createElement('span'); number.className = 'index'; number.textContent = (station.id + 1).toString().padStart(2, '0');
      const name = document.createElement('span'); name.className = 'name'; name.textContent = station.name;
      if (station.id === state.playingStation || station.id === state.selected) { const hint = document.createElement('small'); hint.textContent = t(online && station.id === state.playingStation ? 'NowPlaying' : 'SelectedStation'); name.append(hint); }
      select.append(number, name);
      const favorite = button('', 'favorite ' + station.id + ' ' + (station.favorite ? 0 : 1), 'side'); icon(favorite, 'star'); favorite.setAttribute('aria-pressed', station.favorite); favorite.style.opacity = station.favorite ? '1' : '.5'; favorite.setAttribute('aria-label', t(station.favorite ? 'WebFavoriteRemove' : 'WebFavoriteAdd') + ': ' + station.name);
      const edit = document.createElement('button'); edit.className = 'edit'; edit.textContent = t('WebStationEdit'); edit.dataset.edit = station.id;
      edit.setAttribute('aria-label', t('WebStationEdit') + ': ' + station.name);
      row.append(select, favorite, edit); list.append(row);
    });
  }
  function openEditor(id) {
    const station = stations.find(s => s.id === id);
    if (!station || !online) return;
    editor = {id, revision: stationRevision, key: state.key, ticket: 0, pending: false, message: '', finished: false};
    $('edit-short').value = station.shortName; $('edit-name').value = station.name; $('edit-url').value = station.url;
    $('edit-slot').textContent = (id + 1).toString().padStart(2, '0');
    renderEditor(); enableControls(); $('edit-short').focus();
    $('station-editor').scrollIntoView({block: 'nearest'});
  }
  function validStation(value) {
    const name = (value, max) => value.length > 0 && encoder.encode(value).length <= max && !/^ | $|[\u0000-\u001f\u007f-\u009f\u2028\u2029]/u.test(value) && !Array.from(value).some(c => c.codePointAt(0) >= 0xd800 && c.codePointAt(0) <= 0xdfff);
    const url = value.url;
    const match = /^https?:\/\/([a-zA-Z0-9.-]+)(?::([0-9]+))?([/?].*)?$/.exec(url);
    const labels = match?.[1].split('.') || [];
    const tail = match?.[3] || '';
    const validUrl = match && labels.every(v => v.length > 0 && v.length <= 63 && /^[a-zA-Z0-9](?:[a-zA-Z0-9-]*[a-zA-Z0-9])?$/.test(v)) &&
      (!match[2] || Number(match[2]) > 0 && Number(match[2]) <= 65535) &&
      /^(?:[a-zA-Z0-9\-._~!$&'()*+,;=:@/?]|%[a-fA-F0-9]{2})*$/.test(tail) && !/%(?:0[0-9a-f]|1[0-9a-f]|7f)/i.test(tail) && encoder.encode(url).length <= 255;
    return name(value.shortName, 23) && name(value.name, 63) && validUrl;
  }
  function validEditor() { return validStation({shortName:$('edit-short').value, name:$('edit-name').value, url:$('edit-url').value}); }
  function renderEditor() {
    $('station-editor').hidden = !editor;
    if (!editor) return;
    if (editor.pending && editor.ticket) {
      if (editor.key !== state.key) { editor.message = 'WebStationUnknown'; editor.pending = false; }
      else if (state.stationEditId === editor.ticket && [2, 3].includes(state.stationEditSave)) {
        editor.message = state.stationEditSave === 2 ? 'WebStationSaved' : 'WebStationError';
        editor.pending = false; editor.finished = state.stationEditSave === 2;
      } else if ((state.stationEditId && ((state.stationEditId - editor.ticket) >>> 0) < 0x80000000) || Date.now() - editor.started > 20000) {
        editor.message = 'WebStationUnknown'; editor.pending = false;
      }
    }
    const changed = editor.key !== state.key || editor.revision !== stationRevision;
    if (!editor.pending && !editor.finished && changed && !['WebStationUnknown', 'WebStationError'].includes(editor.message)) editor.message = 'WebStationChanged';
    const blocked = editor.finished || ['WebStationChanged', 'WebStationUnknown', 'WebStationError'].includes(editor.message);
    [['short', 23], ['name', 63], ['url', 255]].forEach(([field, max]) => {
      const input = $('edit-' + field), size = encoder.encode(input.value).length;
      input.disabled = editor.pending || editor.finished;
      input.setAttribute('aria-invalid', size > max || !size);
      $('edit-' + field + '-count').textContent = size + ' / ' + max + ' ' + t('WebStationBytes');
    });
    $('edit-save').disabled = !online || !!uploadXhr || editor.pending || editor.reloading || blocked || state.stationSave === 1;
    $('edit-cancel').disabled = editor.pending;
    $('edit-cancel').textContent = t(editor.finished ? 'WebStationClose' : 'Cancel');
    $('edit-reload').hidden = !blocked || editor.finished;
    $('edit-reload').disabled = !online || editor.reloading || state.stationSave === 1;
    $('edit-status').textContent = editor.pending ? t('FavoriteSaving') : editor.message ? t(editor.message) : '';
  }
  $('station-editor').addEventListener('submit', async event => {
    event.preventDefault();
    if (!editor || $('edit-save').disabled) return;
    if (!validEditor()) { editor.message = 'WebStationInvalid'; renderEditor(); return; }
    const active = editor;
    const body = [active.id, active.revision, $('edit-short').value, $('edit-name').value, $('edit-url').value].join('\n');
    active.pending = true; active.started = Date.now(); active.message = ''; renderEditor();
    try {
      const result = await api('/api/station', {method: 'POST', headers: {'Content-Type':'text/plain; charset=utf-8', 'X-Picardio-Key':active.key}, body});
      if (!result.accepted || !Number.isInteger(result.id) || result.id <= 0) throw new Error('WebUncertain');
      active.ticket = result.id;
    } catch (error) {
      active.pending = false;
      active.message = error.message === 'WebUncertain' ? 'WebStationUnknown' : error.message;
    }
    renderEditor(); await poll();
  });
  $('edit-cancel').addEventListener('click', () => { if (editor?.pending) return; editor = null; renderEditor(); enableControls(); });
  $('edit-reload').addEventListener('click', async () => {
    if (!editor || editor.pending || editor.reloading) return;
    const active = editor;
    active.reloading = true; renderEditor();
    try {
      const result = await api('/api/stations');
      if (editor !== active) return;
      stations = result.entries; stationRevision = result.revision; stationSignature = '';
      openEditor(active.id); renderStations(); enableControls();
    } catch (error) { if (editor === active) active.message = error.message; }
    finally { active.reloading = false; if (editor === active) renderEditor(); }
  });
  ['short', 'name', 'url'].forEach(field => $('edit-' + field).addEventListener('input', () => { if (editor?.message === 'WebStationInvalid') editor.message = ''; renderEditor(); }));
    function jsonSyntaxError(text) {
      let i = 0;
      const fail = (kind, at = i, name = '') => { throw { pos: at, kind: kind || (i >= text.length ? 'end' : 'syntax'), name }; };
      const space = () => { while (i < text.length && ' \t\n\r'.includes(text[i])) i++; };
      const string = () => {
        const start = ++i;
        while (i < text.length) {
          const c = text.charCodeAt(i);
          if (c === 34) return text.slice(start, i++);
          if (c < 32) fail();
          if (c === 92) {
            const e = text[++i];
            if (e === 'u' && /^[0-9a-fA-F]{4}$/.test(text.slice(i + 1, i + 5))) i += 5;
            else if (e !== undefined && '"\\/bfnrt'.includes(e)) i++;
            else fail();
          } else i++;
        }
        fail();
      };
      const number = () => {
        const pattern = /-?(0|[1-9][0-9]*)(\.[0-9]+)?([eE][+-]?[0-9]+)?/y;
        pattern.lastIndex = i;
        if (!pattern.exec(text)) fail();
        i = pattern.lastIndex;
      };
      const word = w => { if (!text.startsWith(w, i)) fail(); i += w.length; };
      const value = depth => {
        if (depth > 16) fail('depth');
        space();
        const c = text[i];
        if (c === '{' || c === '[') {
          const close = c === '{' ? '}' : ']';
          const names = new Set();
          i++;
          space();
          if (text[i] === close) { i++; return; }
          for (;;) {
            if (c === '{') {
              space();
              if (text[i] !== '"') fail();
              const at = i, name = JSON.parse('"' + string() + '"');
              if (names.has(name)) fail('duplicate', at, name);
              names.add(name);
              space();
              if (text[i] !== ':') fail();
              i++;
            }
            value(depth + 1);
            space();
            if (text[i] === close) { i++; return; }
            if (text[i] !== ',') fail();
            i++;
          }
        }
        if (c === '"') string();
        else if (c === 't') word('true');
        else if (c === 'f') word('false');
        else if (c === 'n') word('null');
        else number();
      };
      try {
        value(0);
        space();
        if (i < text.length) fail('trailing');
        return null;
      } catch (error) {
        if (error && error.kind) return error;
        throw error;
      }
    }


  function fullList(entries) {
    const result = Array.from({length:70}, (_, id) => ({id, shortName:'', name:'', url:'', favorite:false}));
    const seen = new Set();
    for (const row of entries) {
      if (!Number.isInteger(row.id) || row.id < 0 || row.id >= 70 || seen.has(row.id)) throw new Error('WebListInvalid');
      seen.add(row.id); result[row.id] = {...row};
    }
    return result;
  }
  function backupText(rows) {
    const entries = rows.map((s, i) => '    ' + JSON.stringify({slot:i + 1, shortName:s.shortName, name:s.name, url:s.url, preset:s.favorite}));
    return '{\n  "format": "RetroRadioTab5-Sender",\n  "version": 1,\n  "stations": [\n' + entries.join(',\n') + '\n  ]\n}\n';
  }
  function parseBackup(text) {
    const invalid = slot => { const error = new Error('WebListInvalid'); error.slot = slot; throw error; };
    if (jsonSyntaxError(text)) invalid();
    const data = JSON.parse(text);
    const keys = (value, expected) => value && typeof value === 'object' && !Array.isArray(value) && Object.keys(value).length === expected.length && expected.every(k => Object.hasOwn(value, k));
    if (!keys(data, ['format','version','stations']) || !['RetroRadioTab5-Sender','RetroRadio-Crow-Sender','RetroRadio-Crow10-Sender'].includes(data.format) || data.version !== 1 || !Array.isArray(data.stations) || data.stations.length !== 70) invalid();
    const rows = new Array(70), seen = new Set();
    for (const s of data.stations) {
      if (!keys(s, ['slot','shortName','name','url','preset']) || !Number.isInteger(s.slot) || s.slot < 1 || s.slot > 70 || seen.has(s.slot)) invalid();
      seen.add(s.slot);
      if (typeof s.shortName !== 'string' || typeof s.name !== 'string' || typeof s.url !== 'string' || typeof s.preset !== 'boolean' ||
          (s.url ? !validStation(s) : s.shortName || s.name || s.preset)) invalid(s.slot);
      rows[s.slot - 1] = {id:s.slot - 1, shortName:s.shortName, name:s.name, url:s.url, favorite:s.preset};
    }
    return rows;
  }
  async function openList(file = null) {
    if (!online || editor || listDraft || listLoading) return;
    listLoading = true; enableControls();
    const key = state.key;
    $('list-error').hidden = true;
    try {
      const current = await api('/api/stations');
      const original = fullList(current.entries);
      let rows = original.map(s => ({...s}));
      if (file) {
        if (file.size > 65536) throw new Error('WebListSize');
        let text;
        try { text = new TextDecoder('utf-8', {fatal:true}).decode(await file.arrayBuffer()); }
        catch (_) { throw new Error('WebListInvalid'); }
        rows = parseBackup(text);
      }
      listDraft = {original, rows, order:Array.from({length:70}, (_, i) => i), revision:current.revision, key, file:file?.name || '', importing:!!file, ticket:0, pending:false, finished:false, message:'', renderVersion:0, rendered:''};
      $('list-target').value = '1'; renderList(); $('list-save').focus(); $('list-preview').scrollIntoView({block:'nearest'});
    } catch (error) {
      $('list-error').hidden = false;
      $('list-error').textContent = (error.slot ? t('WebListSlot') + ' ' + error.slot + ': ' : '') + t(error.message) + (error.message === 'WebListInvalid' ? ' ' + t('WebListUrlHint') : '');
    }
    finally { listLoading = false; enableControls(); }
  }
  function moveSlot(from, to) {
    if (!listDraft || listDraft.importing || listDraft.pending || listDraft.finished || listDraft.message || !Number.isInteger(from) || !Number.isInteger(to) || from < 0 || from >= 70 || to < 0 || to >= 70) return;
    listDraft.rows.splice(to, 0, listDraft.rows.splice(from, 1)[0]);
    listDraft.order.splice(to, 0, listDraft.order.splice(from, 1)[0]);
    listDraft.source = to; ++listDraft.renderVersion; renderList();
  }
  function renderList() {
    $('list-preview').hidden = !listDraft;
    if (!listDraft) return;
    const d = listDraft;
    if (d.pending && d.ticket) {
      if (d.key !== state.key) { d.message = 'WebStationUnknown'; d.pending = false; }
      else if (state.stationListId === d.ticket && [2, 3].includes(state.stationListSave)) {
        d.pending = false; d.finished = state.stationListSave === 2; d.message = d.finished ? 'WebListSaved' : 'WebStationError';
      } else if ((state.stationListId && ((state.stationListId - d.ticket) >>> 0) < 0x80000000) || Date.now() - d.started > 20000) { d.pending = false; d.message = 'WebStationUnknown'; }
    }
    if (!d.pending && !d.finished && !d.message && (d.key !== state.key || d.revision !== state.stationRevision)) d.message = 'WebStationChanged';
    const blocked = d.pending || d.finished || !!d.message;
    $('list-filename').textContent = d.file ? t('WebListFile') + ': ' + d.file : '';
    $('list-warning').textContent = d.importing ? t('WebListReplace') : '';
    $('list-identity').hidden = $('list-url-hint').hidden = !d.importing;
    const changed = d.rows.filter((s,i) => ['shortName','name','url','favorite'].some(k => s[k] !== d.original[i][k])).length;
    $('list-summary').textContent = t('Stations') + ': ' + d.rows.filter(s => s.url).length + ', ' + t('Favorites') + ': ' + d.rows.filter(s => s.favorite).length + ', ' + t('WebListEmptyPlural') + ': ' + d.rows.filter(s => !s.url).length + '. ' + t('WebListChanged') + ': ' + changed;
    $('list-move').hidden = d.importing;
    $('list-source').disabled = $('list-target').disabled = $('list-move-button').disabled = blocked;
    $('list-save').disabled = !online || !!uploadXhr || blocked || state.stationSave === 1 || (!d.importing && d.order.every((v,i) => v === i));
    $('list-cancel').disabled = d.pending;
    $('list-cancel').textContent = t(d.finished ? 'WebStationClose' : 'Cancel');
    $('list-status').textContent = d.pending ? t('FavoriteSaving') : d.message ? t(d.message) : '';
    const signature = [d.renderVersion,language,blocked].join('|');
    if (d.rendered === signature) return;
    d.rendered = signature;
    $('list-source').replaceChildren(); $('list-rows').replaceChildren();
    d.rows.forEach((s,i) => {
      const title = String(i + 1).padStart(2,'0') + ' · ' + (s.shortName || t('WebListEmpty')) + (s.favorite ? ' ★' : '');
      const option = document.createElement('option'); option.value = i; option.textContent = title; $('list-source').append(option);
      const row = document.createElement('div'); row.className = 'draft-row';
      const number = document.createElement('strong'); number.textContent = String(i + 1).padStart(2,'0');
      const name = document.createElement('span'); name.textContent = (s.name || t('WebListEmpty')) + (s.favorite ? ' ★' : '');
      const detail = document.createElement('small'); detail.textContent = d.importing ? s.url : t('WebListPrevious') + ': ' + (d.order[i] + 1); name.append(detail); row.append(number,name);
      row.draggable = !d.importing && !blocked;
      row.addEventListener('dragstart', event => { event.dataTransfer.setData('text/plain', String(i)); event.dataTransfer.effectAllowed = 'move'; });
      row.addEventListener('dragover', event => { if (!blocked && !d.importing) event.preventDefault(); });
      row.addEventListener('drop', event => { event.preventDefault(); const raw = event.dataTransfer.getData('text/plain'); if (/^\d+$/.test(raw)) moveSlot(Number(raw), i); });
      $('list-rows').append(row);
    });
    $('list-source').value = String(d.source || 0);
  }
  async function saveList() {
    if (!listDraft || $('list-save').disabled) return;
    const d = listDraft;
    const body = d.importing ? [d.revision, ...d.rows.flatMap(s => [s.shortName,s.name,s.url,s.favorite ? '1' : '0'])].join('\n') : [d.revision,...d.order].join('\n');
    d.pending = true; d.started = Date.now(); renderList(); enableControls();
    try {
      const result = await api(d.importing ? '/api/stations/import' : '/api/stations/order', {method:'POST', headers:{'Content-Type':'text/plain; charset=utf-8','X-Picardio-Key':d.key}, body});
      if (!result.accepted || !Number.isInteger(result.id) || result.id <= 0) throw new Error('WebUncertain');
      d.ticket = result.id;
    } catch (error) { d.pending = false; d.message = error.message === 'WebUncertain' ? 'WebStationUnknown' : error.message; }
    renderList(); await poll();
  }
  $('list-sort').addEventListener('click', () => openList());
  $('list-import').addEventListener('click', () => $('list-file').click());
  $('list-file').addEventListener('change', async () => { const file = $('list-file').files[0]; $('list-file').value = ''; if (file) await openList(file); });
  $('list-move-button').addEventListener('click', () => moveSlot(Number($('list-source').value), Number($('list-target').value) - 1));
  $('list-save').addEventListener('click', saveList);
  $('list-cancel').addEventListener('click', () => { if (listDraft?.pending) return; listDraft = null; renderList(); enableControls(); });
  $('list-export').addEventListener('click', async () => {
    if ($('list-export').disabled) return;
    listLoading = true; enableControls();
    try {
      const current = await api('/api/stations');
      const url = URL.createObjectURL(new Blob([backupText(fullList(current.entries))], {type:'application/json'}));
      const link = document.createElement('a'); link.href = url; link.download = 'picardio-sender.json'; link.click(); setTimeout(() => URL.revokeObjectURL(url), 1000);
      feedback('WebListExported', 15000);
    } catch (error) { feedback(error.message); }
    finally { listLoading = false; enableControls(); }
  });

  function renderFiles() {
    const signature = JSON.stringify([files, language, state.sdState, state.browserId, state.browserState]);
    if (signature === fileSignature) return;
    fileSignature = signature;
    $('folder-path').textContent = files?.path || '/';
    const valid = files && files.id === state.browserId && [1, 2].includes(files.state) && state.sdState === 2;
    $('file-state').textContent = t(state.sdState !== 2 ? 'SdUnavailable' : !valid ? state.browserState === 3 ? 'FileError' : 'FileLoading' : files.state === 2 ? 'BrowserLimited' : files.skipped ? 'BrowserSkipped' : files.entries.length ? 'SdReady' : 'BrowserEmpty');
    const list = $('file-list'); list.replaceChildren();
    if (valid) files.entries.forEach(entry => {
      const row = document.createElement('div'); row.className = 'row';
      const choose = button('', 'sd.select ' + files.id + ' ' + entry.index, 'entry');
      const name = document.createElement('span'); name.className = 'name'; name.textContent = entry.name;
      const hint = document.createElement('small'); hint.textContent = t(entry.directory ? 'WebFolder' : 'WebFile'); name.append(hint); choose.append(name); row.append(choose);
      choose.setAttribute('aria-label', t(entry.directory ? 'OpenFolder' : 'Play') + ': ' + entry.name);
      if (entry.directory) { const play = button('', 'sd.folder ' + files.id + ' ' + entry.index, 'side'); icon(play, 'play'); play.setAttribute('aria-label', t('WebFolderPlay') + ': ' + entry.name); row.append(play); }
      list.append(row);
    });
  }
  function renderUpload() {
    $('upload').hidden = !state?.uploadAvailable;
    if (!state?.uploadAvailable) return;
    const working = [1, 2, 3].includes(state.uploadPhase);
    const available = files && files.path !== '/' && files.media === state.media && files.id === state.browserId && [1, 2].includes(files.state) && state.sdState === 2;
    if (!uploadXhr && !working && (uploadTarget !== files?.path || uploadMedia !== state.media)) {
      uploadTarget = files?.path || ''; uploadMedia = state.media;
      $('cover-file').value = ''; uploadMessage = '';
    }
    const signal = [state.uploadId, state.uploadPhase, state.uploadResult].join('|');
    if (!uploadXhr && signal !== uploadSeen && state.uploadId) {
      uploadSeen = signal;
      uploadMessage = state.uploadPhase === 4 ? uploadResults[state.uploadResult] : 'WebUploadWorking';
      if (state.uploadPhase === 4 && state.uploadResult === 0) { $('cover-file').value = ''; }
    }
    $('upload-target').textContent = working ? state.uploadFolder : uploadTarget || '/';
    $('cover-file').disabled = !online || !!uploadXhr || working || !available;
    $('cover-choose').disabled = $('cover-file').disabled;
    $('cover-filename').textContent = $('cover-file').files[0]?.name || t('WebNoImage');
    $('upload-send').disabled = $('cover-file').disabled || !$('cover-file').files.length;
    $('upload-cancel').hidden = !uploadXhr && !working;
    $('upload-cancel').disabled = !online && !uploadXhr;
    $('upload-progress').hidden = !uploadXhr && !working;
    if (!uploadXhr && working) $('upload-progress').removeAttribute('value');
    $('upload-status').textContent = t(uploadMessage || (available ? 'WebUploadHint' : 'WebUploadNoFolder'));
  }
  async function sendUpload() {
    const file = $('cover-file').files[0];
    if (!file || !online || uploadXhr || [1, 2, 3].includes(state.uploadPhase)) return;
    const target = uploadTarget, media = uploadMedia, browserId = state.browserId;
    if (file.size < 100 || file.size > 1000000) { uploadMessage = 'WebUploadInvalid'; renderUpload(); return; }
    const signature = new Uint8Array(await file.slice(0, 3).arrayBuffer());
    if (signature[0] !== 255 || signature[1] !== 216 || signature[2] !== 255) { uploadMessage = 'WebUploadInvalid'; renderUpload(); return; }
    if (!online || uploadXhr || [1, 2, 3].includes(state.uploadPhase) || $('cover-file').files[0] !== file) return;
    if (!files || files.path !== target || files.media !== media || files.id !== browserId || state.browserId !== browserId || state.media !== media) { uploadMessage = 'WebUploadCard'; renderUpload(); return; }
    // Während des Empfangs bedient derselbe HTTP-Task die Übertragung. Statusabgleich setzt danach fort.
    const xhr = new XMLHttpRequest(); uploadXhr = xhr; uploadMessage = 'WebUploadReceiving';
    uploadBefore = state.uploadId; uploadUncertain = false; uploadAborted = false;
    xhr.open('POST', '/api/cover'); xhr.timeout = 35000;
    xhr.setRequestHeader('Content-Type', 'image/jpeg'); xhr.setRequestHeader('X-Picardio-Key', state.key);
    xhr.setRequestHeader('X-Picardio-Folder', encodeURIComponent(target)); xhr.setRequestHeader('X-Picardio-Media', String(media)); xhr.setRequestHeader('X-Picardio-Replace', '1');
    xhr.upload.onprogress = event => { if (event.lengthComputable) $('upload-progress').value = Math.round(event.loaded * 100 / event.total); };
    xhr.onload = () => {
      try { const result = JSON.parse(xhr.responseText); uploadMessage = xhr.status === 202 ? 'WebUploadWorking' : texts[result.error] ? result.error : 'WebUploadError'; }
      catch (_) { uploadMessage = 'WebUploadUnknown'; }
    };
    xhr.onerror = xhr.ontimeout = () => { uploadUncertain = true; uploadMessage = 'WebUploadUnknown'; };
    xhr.onabort = () => { uploadAborted = uploadUncertain = true; uploadMessage = 'WebUploadPending'; };
    xhr.onloadend = () => { uploadXhr = null; renderUpload(); poll(); };
    $('upload-progress').value = 0; renderUpload(); enableControls(); xhr.send(file);
  }
  $('cover-choose').addEventListener('click', () => $('cover-file').click());
  $('cover-file').addEventListener('change', () => { uploadMessage = ''; renderUpload(); });
  $('upload-send').addEventListener('click', sendUpload);
  $('upload-cancel').addEventListener('click', async () => {
    if (uploadXhr) { uploadXhr.abort(); return; }
    if (!online || !state?.uploadId) return;
    try {
      await api('/api/cover/cancel', {method: 'POST', headers: {'X-Picardio-Key':state.key, 'X-Picardio-Upload':String(state.uploadId)}});
      uploadMessage = 'WebUploadPending';
    } catch (error) { uploadMessage = error.message; }
    renderUpload(); poll();
  });
  async function poll() {
    if (polling || uploadXhr) return;
    polling = true;
    try {
      const next = await api('/api/state');
      const previous = state;
      state = next; online = true;
      if (previous && previous.key !== state.key) {
        // Revisionen beginnen nach einem Neustart erneut. Ein fehlgeschlagener Abruf muss wiederholt werden.
        stations = []; stationRevision = -1; stationSignature = '';
        files = null; fileSignature = '';
      }
      if (uploadUncertain) {
        if (state.uploadId === uploadBefore && ![1, 2, 3].includes(state.uploadPhase)) uploadMessage = uploadAborted ? 'WebUploadCancelled' : 'WebUploadError';
        uploadUncertain = false;
      }
      if (language !== state.language) { language = state.language; translate(); }
      if (stationRevision !== state.stationRevision || (previous && previous.stationState !== state.stationState)) {
        const result = await api('/api/stations'); stations = result.entries; stationRevision = result.revision; stationSignature = '';
      }
      if (activeTab === 'sd' && (!files || files.id !== state.browserId || files.state !== state.browserState || files.media !== state.media)) files = await api('/api/files');
      if (!state.stationLastWasEdit && previous?.stationSave !== state.stationSave && state.stationSave === 3) feedback('FavoriteError');
      if (!state.stationLastWasEdit && previous?.stationSave !== state.stationSave && state.stationSave === 2) feedback('FavoriteSaved', 3000);
    } catch (error) { if (error.message !== 'WebChanged') online = false; }
    finally { polling = false; render(); }
  }
  document.addEventListener('click', event => {
    const target = event.target.closest('button'); if (!target || target.disabled) return;
    if (target.dataset.command) command(target.dataset.command);
    if (target.dataset.edit !== undefined && !editor && !listDraft && !listLoading) openEditor(Number(target.dataset.edit));
    if (target.dataset.tab) {
      activeTab = target.dataset.tab;
      document.querySelectorAll('[data-tab]').forEach(e => { const active = e.dataset.tab === activeTab; e.classList.toggle('active', active); if (active) e.setAttribute('aria-current', 'page'); else e.removeAttribute('aria-current'); });
      document.querySelectorAll('.view').forEach(e => { e.hidden = e.id !== activeTab + '-view'; });
      if (activeTab === 'sd' && online && (!files || !state.browserId)) command('sd.open'); else poll();
    }
  });
  $('search').addEventListener('input', () => { if (state) { renderStations(); enableControls(); } });
  document.addEventListener('visibilitychange', () => { if (!document.hidden) poll(); });
  // Überlagerte Texte reservieren die größte Höhe auch bei schmalen Ansichten.
  document.querySelectorAll('.feedback').forEach(slot => {
    feedbackKeys.forEach(key => {
      const message = document.createElement('div');
      message.className = 'notice';
      message.dataset.text = key;
      message.setAttribute('role', 'status');
      slot.append(message);
    });
  });
  translate(); render(); poll(); setInterval(poll, 1200);
})();
