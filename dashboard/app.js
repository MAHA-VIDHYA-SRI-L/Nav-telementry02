(() => {
  const $ = id => document.getElementById(id);
  const set = (id, value) => { $(id).textContent = value == null ? '—' : value; };
  const fmt = (v, places = 2) => v != null && v !== '' && Number.isFinite(Number(v)) ? Number(v).toFixed(places) : '—';
  const series = { altitude: [], pressure: [], temperature: [] };
  let port = null, reader = null, keepReading = false;
  const MAX = 60;

  function update(d) {
    if (!d || d.type !== 'telemetry') return;
    set('sequence', d.seq ?? '—');
    set('lastPacket', new Date().toLocaleTimeString());
    const fix = d.gpsFix === true && Number.isFinite(Number(d.lat)) && Number.isFinite(Number(d.lon));
    set('gpsFix', fix ? '3D/position valid' : 'No valid fix');
    $('gpsFix').className = fix ? '' : 'muted';
    set('latitude', fix ? fmt(d.lat, 6) : '—'); set('longitude', fix ? fmt(d.lon, 6) : '—');
    set('gpsAltitude', d.gpsAltM == null ? '—' : fmt(d.gpsAltM));
    set('altitude', d.altitudeM == null ? '—' : fmt(d.altitudeM));
    set('pressure', d.pressureHpa == null ? '—' : fmt(d.pressureHpa));
    set('temperature', d.temperatureC == null ? '—' : fmt(d.temperatureC));
    set('roll', d.rollDeg == null ? '—' : fmt(d.rollDeg)); set('pitch', d.pitchDeg == null ? '—' : fmt(d.pitchDeg)); set('yaw', d.yawDeg == null ? '—' : fmt(d.yawDeg));
    set('viewRoll', `${fmt(d.rollDeg, 1)}°`); set('viewPitch', `${fmt(d.pitchDeg, 1)}°`); set('viewYaw', `${fmt(d.yawDeg, 1)}°`);
    if ([d.rollDeg, d.pitchDeg, d.yawDeg].every(x => Number.isFinite(Number(x)))) {
      $('rocket').style.transform = `rotateZ(${-Number(d.rollDeg)}deg) rotateX(${Number(d.pitchDeg)}deg) rotateY(${Number(d.yawDeg)}deg)`;
    }
    push('altitude', d.altitudeM); push('pressure', d.pressureHpa); push('temperature', d.temperatureC);
    set('rawLine', JSON.stringify(d)); $('receiverStatus').textContent = 'Receiving telemetry';
  }
  function push(k, v) { const n = Number(v); series[k].push(v != null && v !== '' && Number.isFinite(n) ? n : null); if (series[k].length > MAX) series[k].shift(); }

  function draw(id, values, color) {
    const canvas = $(id), rect = canvas.getBoundingClientRect(), dpr = window.devicePixelRatio || 1;
    if (!rect.width) return;
    canvas.width = Math.round(rect.width * dpr); canvas.height = Math.round(78 * dpr);
    const ctx = canvas.getContext('2d'); ctx.scale(dpr, dpr);
    const w = rect.width, h = 78, valid = values.filter(Number.isFinite);
    ctx.clearRect(0, 0, w, h); ctx.strokeStyle = '#2d3947'; ctx.lineWidth = 1;
    for (let i = 0; i < 3; i++) { const y = 12 + i * 25; ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke(); }
    if (!valid.length) { ctx.fillStyle = '#718092'; ctx.font = '10px system-ui'; ctx.fillText('Waiting for telemetry', 3, 45); return; }
    let min = Math.min(...valid), max = Math.max(...valid); if (min === max) { min -= 1; max += 1; }
    const pad = (max - min) * .12; min -= pad; max += pad;
    const pts = values.map((v, i) => v == null ? null : [values.length < 2 ? w : i * (w / (MAX - 1)), h - 9 - ((v - min) / (max - min)) * (h - 20)]);
    ctx.beginPath(); ctx.strokeStyle = color; ctx.lineWidth = 2; ctx.lineJoin = 'round'; ctx.lineCap = 'round';
    let started = false;
    pts.forEach(p => { if (!p) { started = false; return; } if (!started) { ctx.moveTo(...p); started = true; } else ctx.lineTo(...p); }); ctx.stroke();
    const last = pts.filter(Boolean).at(-1); if (last) { ctx.beginPath(); ctx.fillStyle = color; ctx.arc(last[0], last[1], 3, 0, Math.PI * 2); ctx.fill(); }
  }
  function drawAll() { draw('altChart', series.altitude, '#71d6da'); draw('pressureChart', series.pressure, '#a78bfa'); draw('tempChart', series.temperature, '#ff986b'); }

  async function connect() {
    if (!('serial' in navigator)) { alert('Web Serial is unavailable. Use a supported Chromium browser on localhost.'); return; }
    try {
      port = await navigator.serial.requestPort(); await port.open({ baudRate: 115200 });
      $('connectBtn').textContent = 'Disconnect'; $('linkState').className = 'state online'; $('linkState').innerHTML = '<i></i>Connected'; $('receiverStatus').textContent = 'Serial port open';
      keepReading = true;
      const decoder = new TextDecoder(); let pending = '';
      while (port.readable && keepReading) {
        reader = port.readable.getReader();
        try {
          while (keepReading) {
            const { value, done } = await reader.read(); if (done) break;
            pending += decoder.decode(value, { stream: true });
            let newline;
            while ((newline = pending.indexOf('\n')) >= 0) {
              const line = pending.slice(0, newline).trim(); pending = pending.slice(newline + 1);
              if (!line) continue;
              try { const obj = JSON.parse(line); if (obj.type === 'status') { $('receiverStatus').textContent = obj.ok ? `Receiver ready (${obj.role || 'status'})` : `Receiver error: ${obj.error || 'unknown'}`; } update(obj); }
              catch (_) { set('rawLine', `Ignored malformed serial line: ${line.slice(0, 120)}`); }
            }
          }
        } catch (err) { if (keepReading) throw err; }
        finally { reader.releaseLock(); reader = null; }
      }
    } catch (err) {
      if (err.name !== 'NotFoundError') $('receiverStatus').textContent = `Serial error: ${err.message}`;
      await disconnect();
    }
  }
  async function disconnect() {
    keepReading = false;
    if (reader) { try { await reader.cancel(); } catch (_) {} }
    if (port) { try { await port.close(); } catch (_) {} }
    port = null; $('connectBtn').textContent = 'Connect receiver'; $('linkState').className = 'state offline'; $('linkState').innerHTML = '<i></i>Disconnected';
    if ($('receiverStatus').textContent === 'Receiving telemetry' || $('receiverStatus').textContent === 'Serial port open') $('receiverStatus').textContent = 'Disconnected';
  }
  $('connectBtn').addEventListener('click', () => port ? disconnect() : connect());
  if ('serial' in navigator) navigator.serial.addEventListener('disconnect', disconnect);
  window.addEventListener('resize', drawAll); window.setInterval(drawAll, 700); drawAll();
})();
