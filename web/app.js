'use strict';
const el = id => document.getElementById(id);
const put = (id, value) => { el(id).textContent = value; };
const percent = n => Math.round(n*100)+'%';
const duration = t => t < 60 ? t+'s' : t < 3600 ? Math.floor(t/60)+'m '+t%60+'s' :
  Math.floor(t/3600)+'h '+Math.floor(t%3600/60)+'m';
const stamp = e => e.epoch ? new Date(e.epoch*1000).toLocaleTimeString([], {hour12:false}) : '+'+duration(e.at);

function render(data) {
  const {valid, crying, events, uptime} = data;
  document.body.dataset.state = !valid ? 'unknown' : crying ? 'cry' : 'quiet';
  el('sim').hidden = !data.simulation;
  put('link','Connected');
  put('state', !valid ? 'No reading' : crying ? 'Baby crying' : 'Not crying');
  put('detail', !valid ? 'Waiting for valid audio and inference' :
      crying ? 'Detected for '+duration(uptime-events[0].at) : 'Monitoring for crying');
  put('confidence',valid ? percent(data.score) : '—');
  put('last',events.length ? stamp(events[0]) : 'None yet');
  put('session',data.session);
  put('total',data.total);
  put('uptime','Uptime '+duration(uptime));
  put('cloud',data.simulation ? 'Cloud disabled' : data.cloud ? 'RainMaker online' : 'RainMaker offline');
  put('missed',data.missed ? 'Missed alert requests: '+data.missed : '');
  el('rows').replaceChildren(...events.map(e => {
    const row = document.createElement('tr');
    const length = e.duration === -1 ? 'Ongoing' : e.duration < 0 ? 'Unknown' : duration(e.duration);
    for (const text of [stamp(e), 'Cry', length, percent(e.score)]) {
      const cell = document.createElement('td');
      cell.textContent = text;
      row.append(cell);
    }
    return row;
  }));
  el('empty').hidden = events.length > 0;
  put('empty','No crying episodes this session');
}

async function poll() {
  const ctrl = new AbortController();
  const timeout = setTimeout(()=>ctrl.abort(), 3500);
  try {
    const r = await fetch('/api/history',{cache:'no-store',signal:ctrl.signal});
    if (!r.ok) throw new Error('Unavailable');
    const data = await r.json();
    render(data);
  } catch {
    document.body.dataset.state = 'offline';
    put('link','Disconnected');
    put('state','Device offline');
    put('detail','Live readings unavailable');
    for (const id of ['last','session','total','confidence','uptime','cloud','missed']) put(id,'—');
    el('rows').replaceChildren();
    put('empty','History unavailable');
    el('empty').hidden = false;
  } finally {
    clearTimeout(timeout);
    setTimeout(poll, 1500);
  }
}
poll();
