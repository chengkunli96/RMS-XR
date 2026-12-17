'use strict';

const $ = selector => document.querySelector(selector);
const $$ = selector => [...document.querySelectorAll(selector)];
const menu = $('.menu-button');
const nav = $('#navigation');
const mobile = matchMedia('(max-width: 740px)');
const reducedMotion = matchMedia('(prefers-reduced-motion: reduce)');

function toggleMenu(open) {
  nav.classList.toggle('open', open);
  menu.setAttribute('aria-expanded', String(open));
  menu.setAttribute('aria-label', open ? 'Close navigation' : 'Open navigation');
  menu.querySelector('use').setAttribute('href', open ? '#close' : '#menu-icon');
}

function adaptMenu() {
  toggleMenu(false);
  menu.hidden = !mobile.matches;
}

adaptMenu();
document.documentElement.classList.add('enhanced');
mobile.addEventListener('change', adaptMenu);
menu.addEventListener('click', () => toggleMenu(!nav.classList.contains('open')));
document.addEventListener('click', event => {
  if (!menu.contains(event.target) && nav.classList.contains('open')) toggleMenu(false);
});
document.addEventListener('keydown', event => {
  if (event.key === 'Escape' && nav.classList.contains('open')) {
    toggleMenu(false);
    menu.focus();
  }
});

const links = $$('#navigation a');
const sections = links.map(link => $(link.hash));
let pending = false;
function highlightSection() {
  const marker = Math.min(innerHeight * 0.34, 250);
  let current = 0;
  sections.forEach((section, i) => {
    if (section.getBoundingClientRect().top <= marker) current = i;
  });
  if (innerHeight + scrollY >= document.documentElement.scrollHeight - 3) current = links.length - 1;
  links.forEach((link, i) => {
    if (i === current) link.setAttribute('aria-current', 'location');
    else link.removeAttribute('aria-current');
  });
  pending = false;
}
function trackSection() {
  if (!pending) requestAnimationFrame(highlightSection);
  pending = true;
}
addEventListener('scroll', trackSection, {passive:true});
addEventListener('resize', trackSection);
addEventListener('load', trackSection);
trackSection();

const film = $('#film');
const cover = $('.cover');
const chapters = $$('.chapters a');
cover.hidden = false;
film.controls = false;
function showControls() {
  cover.hidden = true;
  film.controls = true;
}
function playAt(time) {
  showControls();
  if (time !== undefined) film.currentTime = time;
  film.play().catch(showControls);
}
cover.addEventListener('click', () => playAt());
$('#watch').addEventListener('click', () => playAt());
film.addEventListener('play', showControls);
film.addEventListener('ended', () => {
  cover.hidden = false;
  film.controls = false;
});
chapters.forEach(link => link.addEventListener('click', event => {
  if (event.ctrlKey || event.metaKey || event.altKey || event.shiftKey) return;
  event.preventDefault();
  playAt(Number(link.dataset.time));
  const rect = film.getBoundingClientRect();
  if (rect.top < 66 || rect.bottom > innerHeight) {
    film.scrollIntoView({block:'center',behavior:reducedMotion.matches ? 'instant' : 'smooth'});
  }
}));
film.addEventListener('timeupdate', () => {
  chapters.forEach((link, i) => {
    const active = film.currentTime >= Number(link.dataset.time) &&
      (!chapters[i+1] || film.currentTime < Number(chapters[i+1].dataset.time));
    if (active) link.setAttribute('aria-current', 'true');
    else link.removeAttribute('aria-current');
  });
});

const viewer = $('#viewer');
const viewport = $('.viewport');
const fullFigure = $('.viewport img');
const zoom = $('#zoom');
function setZoom(value, x=0.5, y=0.5) {
  viewport.classList.toggle('zoomed', value);
  zoom.querySelector('span').textContent = value ? '−' : '+';
  zoom.setAttribute('aria-label', value ? 'Zoom out' : 'Zoom in');
  viewport.scrollLeft = viewport.scrollWidth * x - viewport.clientWidth / 2;
  viewport.scrollTop = viewport.scrollHeight * y - viewport.clientHeight / 2;
}
if (typeof viewer.showModal === 'function') {
  $$('.figure-link').forEach(link => link.addEventListener('click', event => {
    if (event.ctrlKey || event.metaKey || event.altKey || event.shiftKey) return;
    event.preventDefault();
    const preview = link.querySelector('img');
    fullFigure.alt = preview.alt;
    fullFigure.style.aspectRatio = preview.getAttribute('width') + ' / ' + preview.getAttribute('height');
    fullFigure.src = link.href;
    $('.viewer-tools a').href = link.href;
    viewer.showModal();
    // The mobile diagram stacks two views of one image. Map taps back to the original.
    const image = event.target.closest('img');
    const rect = image?.getBoundingClientRect();
    const x = rect ? (event.clientX - rect.left) / rect.width : 0.5;
    const y = rect ? (event.clientY - rect.top) / rect.height : 0.5;
    setZoom(mobile.matches && innerHeight > innerWidth, x, y);
  }));
  $('#dismiss').addEventListener('click', () => viewer.close());
  viewer.addEventListener('click', e => { if (e.target === viewer) viewer.close(); });
  zoom.addEventListener('click', () => setZoom(!viewport.classList.contains('zoomed')));
  fullFigure.addEventListener('click', event => {
    const rect = fullFigure.getBoundingClientRect();
    setZoom(!viewport.classList.contains('zoomed'), (event.clientX-rect.left)/rect.width,
      (event.clientY-rect.top)/rect.height);
  });
}

const copy = $('#copy-bib');
let reset;
copy.hidden = false;
copy.addEventListener('click', async () => {
  const code = $('pre code');
  let copied = false;
  try {
    await navigator.clipboard.writeText(code.textContent);
    copied = true;
  } catch {
    const range = document.createRange();
    range.selectNodeContents(code);
    const selection = getSelection();
    selection.removeAllRanges();
    selection.addRange(range);
    try { copied = document.execCommand('copy'); } catch {}
    if (copied) selection.removeAllRanges();
  }
  copy.querySelector('span').textContent = copied ? 'Copied' : 'Text selected';
  copy.querySelector('use').setAttribute('href', copied ? '#check' : '#copy');
  clearTimeout(reset);
  reset = setTimeout(() => {
    copy.querySelector('span').textContent = 'Copy BibTeX';
    copy.querySelector('use').setAttribute('href','#copy');
  }, 2000);
});
