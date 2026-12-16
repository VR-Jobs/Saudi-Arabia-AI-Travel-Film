'use strict';
const byId = id => document.getElementById(id);
const pad = n => String(n).padStart(2, '0');
const stamp = f => pad(Math.floor(f / 1800)) + ':' + pad(Math.floor(f / 30) % 60) + ':' + pad(f % 30);
const picture = s => s.asset.replace('.png', '.jpg');
const nice = text => text.toLowerCase().replace(/\b[a-z]/g, c => c.toUpperCase()).replace('Alula','AlUla');
const featured = [[1,'Empty Quarter'],[21,'AlUla'],[22,'Red Sea'],[38,'Saudi coffee'],[46,'Moonrise']];
const [strip,jump,sample,still,cinema,film] = ['strip','jump','sample','still','cinema','film'].map(byId);
let shots = [], current = 0, mode = 'image', view = 'still', active = 0, timer, handle;
function notify(message) {
  clearTimeout(timer);
  byId('message').textContent = message;
  timer = setTimeout(() => byId('message').textContent = '',2400);
}
async function copy(text, button, success) {
  try {
    await navigator.clipboard.writeText(text);
  } catch {
    const box = document.createElement('textarea');
    box.value = text; box.style.position = 'fixed'; box.style.top = '0';
    document.body.append(box); box.select();
    const ok = document.execCommand('copy'); box.remove(); button.focus();
    if (!ok) return notify('Select the text to copy it manually.');
  }
  notify(success);
}
function feature(delta) {
  active = (active + delta + featured.length) % featured.length;
  const [n, label] = featured[active];
  byId('hero').src = 'stills/s' + pad(n-1) + '.jpg';
  byId('hero').alt = label;
  byId('featured').textContent = pad(n) + '  /  ' + label;
  byId('featured').href = '#shot-' + n;
}
byId('back').onclick = () => feature(-1);
byId('forward').onclick = () => feature(1);
byId('watch').onclick = () => {
  sample.pause();
  cinema.showModal();
  film.currentTime = 0;
  film.play().catch(() => {});
};
byId('close').onclick = () => cinema.close();
cinema.onclose = () => film.pause();
cinema.onclick = e => {if(e.target === cinema) cinema.close();};
byId('inspect').onclick = e => {
  e.preventDefault();
  cinema.close();
  const s = shots.find(x => x.end > film.currentTime*30) || shots.at(-1);
  if(s) { choose(s.id - 1); byId('shots').scrollIntoView(); }
};
function showNotes() {
  const s = shots[current];
  const [x,y,push,lift] = s.camera;
  const camera = 'Source   ' + s.asset + '\nImage-plane travel   (' + x + ', ' + y + ')\nDolly factor   ' + push +
    '\nVertical arc   ' + lift + '\nEffect   ' + s.fx + (s.ink ? ' + contour reveal' : '') +
    (s.accent === 'none' ? '' : ' + ' + s.accent) + '\nTitle center   (' + s.caption.join(', ') +
    ')\nFrame range   [' + s.start + ', ' + s.end + ') at 30 fps\n\n' + s.take;
  byId('timing').textContent = pad(s.id) + ' / 47  ·  ' + stamp(s.start) + '  ·  ' + (s.end-s.start) + ' frames';
  byId('title').textContent = nice(s.title);
  byId('copytext').textContent = mode === 'camera' ? camera : s[mode];
  byId('copytext').scrollTop = 0;
  byId('credit').textContent = {image:'Original ImageGen prompt',motion:'Direction for a new take',camera:'Values from the renderer'}[mode];
  byId('copy').textContent = {image:'Copy prompt',motion:'Copy direction',camera:'Copy settings'}[mode];
  for(const b of byId('mode').children) b.setAttribute('aria-pressed',b.dataset.mode === mode);
}
function guard() {
  const s = shots[current];
  if(view !== 'clip' || sample.paused) return;
  if(!sample.seeking && (sample.currentTime >= s.end / 30 - .008 || sample.currentTime < s.start / 30 - .02)) sample.currentTime = s.start/30;
  handle = requestAnimationFrame(guard);
}
sample.onplay = () => {cancelAnimationFrame(handle); guard();};
sample.onended = () => {if (view === 'clip') playClip();};
function playClip() {
  sample.currentTime = shots[current].start/30;
  sample.play().catch(e => {if(e.name !== 'AbortError') notify('Press play in the video.');});
}
function showMedia() {
  const s = shots[current];
  const key = picture(s);
  const loop = view === 'clip';
  still.hidden = loop; sample.hidden = !loop;
  for(const b of document.querySelectorAll('[data-view]')) b.setAttribute('aria-pressed',b.dataset.view === view);
  if (loop) playClip();
  else {
    sample.pause();
    still.src = (view === 'depth' ? 'depth/' : 'stills/') + key;
    still.alt = nice(s.title) + (view === 'depth' ? ', relative depth' : ', unlettered image');
  }
  const note = {still:'Unlettered image preview',depth:'Relative depth preview · Light is near, dark is far',clip:'English cut · Single shot on repeat'};
  byId('caption').textContent = note[view] + '  /  ' + s.asset + (s.province ? '  /  ' + s.province : '  /  Title sequence');
}
function choose(i, update = true) {
  if(!shots.length) return;
  current = (i + shots.length) % shots.length;
  const s = shots[current];
  jump.value = String(current);
  for(const b of strip.children) b.setAttribute('aria-current',Number(b.dataset.i)===current);
  const b = strip.children[current];
  strip.scrollLeft = b.offsetLeft - strip.offsetLeft - (strip.clientWidth-b.clientWidth)/2;
  showNotes(); showMedia();
  byId('share').href = '#shot-' + s.id;
  if(update) history.replaceState(null,'','#shot-' + s.id);
}
function route() {
  const hit = location.hash.match(/^#shot-(\d{1,2})$/);
  if(hit && Number(hit[1]) > 0 && Number(hit[1]) <= shots.length) {
    choose(Number(hit[1])-1, false);
    byId('shots').scrollIntoView();
  }
}
function init(rows) {
  shots = rows;
  shots.forEach((s,i) => {
    const label = pad(s.id) + '  ' + nice(s.title);
    const b = document.createElement('button');
    b.title = label; b.setAttribute('aria-label', label); b.dataset.i = i;
    const img = new Image(); img.alt = ''; img.src = 'stills/' + picture(s);
    const span = document.createElement('span'); span.textContent = pad(s.id);
    b.append(img, span); strip.append(b);
    b.onclick = () => choose(i);
    jump.add(new Option(label, String(i)));
  });
  jump.onchange = () => choose(Number(jump.value));
  byId('next').onclick = () => choose(current+1);
  byId('prev').onclick = () => choose(current-1);
  strip.onkeydown = e => {
    if(!['ArrowRight','ArrowLeft'].includes(e.key)) return;
    e.preventDefault(); choose(current+(e.key==='ArrowRight'?1:-1));
    strip.children[current].focus({preventScroll:true});
  };
  for(const b of document.querySelectorAll('[data-mode]')) b.onclick = () => {mode=b.dataset.mode;showNotes();};
  for(const b of document.querySelectorAll('[data-view]')) b.onclick = () => {view=b.dataset.view;showMedia();};
  byId('copy').onclick = e => copy(byId('copytext').textContent,e.currentTarget,'Copied to clipboard');
  byId('share').onclick = e => {e.preventDefault(); copy(e.currentTarget.href,e.currentTarget,'Shot link copied');};
  addEventListener('hashchange', route);
  for(const a of document.querySelectorAll('#featured, .pair a')) a.addEventListener('click',() => {if(a.hash === location.hash) route();});
  new IntersectionObserver(entries => {if(!entries[0].isIntersecting) sample.pause();}).observe(sample);
  choose(0,false);route();
}
function brief() {
  const val = id => byId(id).value.trim() || '['+id+']';
  byId('brief').textContent = '$curve-travel-film Plan a 60-second film about ' + val('place') +
    '. Follow ' + val('motif') + ' through ' + val('details') +
    '. Verify local references first. Draft three consecutive test shots with one English image prompt and one motion direction each. Show where the silhouettes meet. Then map 47 shots to 1,800 frames at 30 fps, with English titles, an instrumental score and a loop back to the opening.';
}
byId('builder').oninput = brief; byId('builder').onsubmit = e => e.preventDefault(); brief();
byId('copybrief').onclick = e => copy(byId('brief').textContent,e.currentTarget,'Brief copied');
fetch('shots.json').then(r => {if(!r.ok) throw Error();return r.json();}).then(init).catch(() => {
  byId('error').hidden=false; byId('error').textContent='Could not load the shot list. Reload the page or use the prompt book below.';
});
